#include "Engine.h"

namespace mm
{
namespace
{
constexpr int kSub = 32;   // samples per sub-block: crossover and smoother updates happen at this rate

inline void accMax (std::atomic<float>& a, float v)
{
    if (v > a.load (std::memory_order_relaxed)) a.store (v, std::memory_order_relaxed);
}

inline double bandTarget (float db, bool kill)
{
    if (kill || db <= kBandFloorDb + 1.0e-3f) return 0.0;
    return dbToGain (db);
}
} // namespace

Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) values[(size_t) i] = d[i].def;
}

double Engine::lowpassHz (double s)
{
    if (s > -kDeadZone) return 20000.0;
    const double t = (-s - kDeadZone) / (1.0 - kDeadZone);
    return 20000.0 * std::pow (80.0 / 20000.0, t);
}

double Engine::highpassHz (double s)
{
    if (s < kDeadZone) return 20.0;
    const double t = (s - kDeadZone) / (1.0 - kDeadZone);
    return 20.0 * std::pow (8000.0 / 20.0, t);
}

void Engine::prepare (double sampleRate, int block)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    maxBlock = std::max (1, block);
    reset();
}

void Engine::reset()
{
    lowX = values[LowX]; highX = values[HighX]; subX = values[SubFreq];
    subSplit.reset(); subSplit.set (fs, subX);
    for (int c = 0; c < 2; ++c)
    {
        xLow[c].reset(); xHigh[c].reset(); lowAp[c].reset();
        xLow[c].set (fs, lowX); xHigh[c].set (fs, highX); lowAp[c].set (fs, highX);
        lpf[c].reset(); hpf[c].reset();
    }
    inGain.setTime (fs, 0.02); outGain.setTime (fs, 0.02);
    subOn.setTime (fs, 0.03); stutOn.setTime (fs, 0.005);
    dropLowMul.setTime (fs, 0.01); dropUpMul.setTime (fs, 0.01);
    sweep.setTime (fs, 0.015); res.setTime (fs, 0.02);
    inGain.snap (dbToGain (values[InGain])); outGain.snap (dbToGain (values[OutGain]));
    band[0].snap (bandTarget (values[LowGain], values[LowKill] > 0.5f));
    band[1].snap (bandTarget (values[MidGain], values[MidKill] > 0.5f));
    band[2].snap (bandTarget (values[HighGain], values[HighKill] > 0.5f));
    subOn.snap (values[SubOn] > 0.5f ? 1 : 0);
    stutOn.snap (values[StutOn] > 0.5f ? 1 : 0);
    sweep.snap (values[Sweep]); res.snap (values[Resonance]);

    requested = dropState = values[DropOn] > 0.5f;
    pendingActive = false;
    dropPos = dropState ? 1.0 : 0.0;
    dropLowMul.snap (1); dropUpMul.snap (1);
    gateSlew.snap (1);
    clockPpq = 0;
}

double Engine::fadeSamples() const
{
    const int sync = (int) values[DropSync];
    double sec = values[DropFade] * 0.001;
    if (sync > 0) sec = dropSyncBeats (sync, transport.beatsPerBar) * 60.0 / std::max (20.0, transport.bpm);
    return std::max (0.002 * fs, sec * fs);   // 2 ms minimum: never a click
}

double Engine::nextBoundary (double p) const
{
    const int q = (int) values[DropQuant];
    const double eps = 1.0e-6;
    if (q == 1) return std::ceil (p - eps);
    const double bpb = std::max (1.0, transport.beatsPerBar);
    const double start = transport.barStartPpq;
    return start + std::ceil ((p - start) / bpb - eps) * bpb;
}

void Engine::updateBlock (int)
{
    // band gains: kill switch or the knob at its floor is a full cut
    const double kt = values[KillTime] * 0.001 / 5.0;   // one-pole: ~99% of the way in Kill Time
    for (auto& b : band) b.setTime (fs, kt);
    band[0].target = bandTarget (values[LowGain], values[LowKill] > 0.5f);
    band[1].target = bandTarget (values[MidGain], values[MidKill] > 0.5f);
    band[2].target = bandTarget (values[HighGain], values[HighKill] > 0.5f);

    inGain.target = dbToGain (values[InGain]);
    outGain.target = dbToGain (values[OutGain]);
    subOn.target = values[SubOn] > 0.5f ? 1 : 0;
    stutOn.target = values[StutOn] > 0.5f ? 1 : 0;
    sweep.target = values[Sweep];
    res.target = values[Resonance];

    // drop request: immediate, or at the next beat / bar while the host plays
    const bool want = values[DropOn] > 0.5f;
    if (want != requested)
    {
        requested = want;
        if (want == dropState) pendingActive = false;   // cancelled before it landed
        else if ((int) values[DropQuant] > 0 && transport.playing && transport.hasPpq)
        {
            pendingActive = true;
            pendingState = want;
            pendingPpq = nextBoundary (transport.ppq);
        }
        else { pendingActive = false; dropState = want; }
    }

    // which bands the drop takes out
    const int target = (int) values[DropTarget];
    dropLowMul.target = target == 1 ? 0.0 : 1.0;   // Keep Lows: the lows ignore the drop
    dropUpMul.target = target == 2 ? 0.0 : 1.0;    // Lows Only: mids and highs ignore it

    // gate edge time: 0.5 ms to 25 ms, never more than a quarter of the step
    const double stepSec = stutterBeats()[(int) values[StutRate]] * 60.0 / std::max (20.0, transport.bpm);
    const double sm = values[StutSmooth];
    gateSlew.setTime (fs, std::min (0.0005 + sm * sm * 0.0245, stepSec * 0.25));
}

void Engine::process (const float* inL, const float* inR, float* outL, float* outR, int n)
{
    if (n <= 0) return;
    updateBlock (n);

    if (transport.playing && transport.hasPpq) clockPpq = transport.ppq;
    const double ppqPerSample = std::max (20.0, transport.bpm) / 60.0 / fs;
    const double stepBeats = stutterBeats()[(int) values[StutRate]];
    const double duty = values[StutDuty], depth = values[StutDepth];
    const double fadeStep = 1.0 / fadeSamples();
    const double logA = std::exp (-1.0 / 4.0);   // crossover smoothing per sub-block (~4 sub-blocks)

    float inPk = 0, outPk = 0, bandPk[3] {};
    for (int start = 0; start < n; start += kSub)
    {
        const int len = std::min (kSub, n - start);

        // crossover frequencies glide in log frequency
        auto glide = [logA] (double cur, double target) { return std::exp (std::log (target) + logA * (std::log (cur) - std::log (target))); };
        const double nl = glide (lowX, values[LowX]), nh = glide (highX, values[HighX]), ns = glide (subX, values[SubFreq]);
        if (std::fabs (nl - lowX) > 1.0e-3 || std::fabs (nh - highX) > 1.0e-3 || std::fabs (ns - subX) > 1.0e-3)
        {
            lowX = nl; highX = nh; subX = ns;
            for (int c = 0; c < 2; ++c) { xLow[c].set (fs, lowX); xHigh[c].set (fs, highX); lowAp[c].set (fs, highX); }
            subSplit.set (fs, subX);
        }

        for (int k = 0; k < len; ++k)
        {
            const int i = start + k;
            const double ig = inGain.next();
            double l = inL[i] * ig, r = inR[i] * ig;
            inPk = std::max (inPk, (float) std::max (std::fabs (l), std::fabs (r)));

            // ---- mono sub: high-pass the side signal, so everything below the split is mono
            {
                const double m = 0.5 * (l + r), s = 0.5 * (l - r);
                const double sOn = subOn.next();
                const double sHp = subSplit.high (s);
                const double s2 = s + sOn * (sHp - s);
                l = m + s2; r = m - s2;
            }

            // ---- drop: scheduled change, then the fade
            if (pendingActive && clockPpq >= pendingPpq) { dropState = pendingState; pendingActive = false; }
            const double dTarget = dropState ? 1.0 : 0.0;
            if (dropPos < dTarget) dropPos = std::min (dTarget, dropPos + fadeStep);
            else if (dropPos > dTarget) dropPos = std::max (dTarget, dropPos - fadeStep);
            const double dropGain = std::cos (dropPos * kPi * 0.5);   // equal-power curve
            const double dl = dropLowMul.next(), du = dropUpMul.next();
            const double gDropLow = 1.0 - dl * (1.0 - dropGain);
            const double gDropUp = 1.0 - du * (1.0 - dropGain);

            // ---- isolator: LR8 at Low/Mid, then LR8 at Mid/High on the upper part.
            // The low band goes through the Mid/High all-pass so the three bands sum flat.
            const double g0 = band[0].next() * gDropLow, g1 = band[1].next() * gDropUp, g2 = band[2].next() * gDropUp;
            double ch[2] = { l, r };
            for (int c = 0; c < 2; ++c)
            {
                double lo, up, mid, hi;
                xLow[c].split (ch[c], lo, up);
                lo = lowAp[c].process (lo);
                xHigh[c].split (up, mid, hi);
                const double a = lo * g0, b = mid * g1, h = hi * g2;
                bandPk[0] = std::max (bandPk[0], (float) std::fabs (a));
                bandPk[1] = std::max (bandPk[1], (float) std::fabs (b));
                bandPk[2] = std::max (bandPk[2], (float) std::fabs (h));
                ch[c] = a + b + h;
            }

            // ---- sweep filter
            const double sw = sweep.next(), rs = res.next();
            const double flc = lowpassHz (sw), fhc = highpassHz (sw);
            const double gl = std::tan (kPi * std::min (flc, fs * 0.45) / fs), gh = std::tan (kPi * std::min (fhc, fs * 0.45) / fs);
            const double kRes = 2.0 - 1.9 * rs;                 // Q from 0.5 to 10 on the active side
            const double kl = sw < 0 ? kRes : 1.41421356237;    // inactive side stays Butterworth
            const double kh = sw > 0 ? kRes : 1.41421356237;
            const double wet = clampd (std::fabs (sw) / kDeadZone, 0.0, 1.0);
            for (int c = 0; c < 2; ++c)
            {
                double lp, hp, lp2, hp2;
                lpf[c].process (ch[c], gl, kl, lp, hp);
                hpf[c].process (lp, gh, kh, lp2, hp2);
                // resonance boosts level at the peak; take a little off so sweeps stay usable
                const double comp = 1.0 / (1.0 + 0.5 * rs * wet);
                ch[c] = ch[c] + wet * (hp2 * comp - ch[c]);
            }

            // ---- stutter gate, locked to the beat grid
            double ph = clockPpq / stepBeats;
            ph -= std::floor (ph);
            gateSlew.target = ph < duty ? 1.0 : 1.0 - depth;
            const double gv = gateSlew.next();
            const double so = stutOn.next();
            const double gGate = 1.0 - so * (1.0 - gv);

            const double og = outGain.next() * gGate;
            l = ch[0] * og; r = ch[1] * og;
            outPk = std::max (outPk, (float) std::max (std::fabs (l), std::fabs (r)));
            outL[i] = (float) l; outR[i] = (float) r;

            clockPpq += ppqPerSample;
        }
    }

    accMax (inPeak, inPk);
    accMax (outPeak, outPk);
    for (int b = 0; b < 3; ++b) accMax (bandPeak[b], bandPk[b]);
    gate.store ((float) (1.0 - (values[StutOn] > 0.5f ? 1.0 - gateSlew.v : 0.0)), std::memory_order_relaxed);
    drop.store ((float) dropPos, std::memory_order_relaxed);
    pending.store (pendingActive, std::memory_order_relaxed);
}
} // namespace mm
