// Engine tests: parameter table and presets, flat isolator, kills (depth and no clicks), band floor,
// sweep filter direction, drop fade timing, drop targets, quantised drops, the stutter gate grid,
// mono sub, every preset stable, and CPU headroom.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <string>

using namespace mm;

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static const double fs = 48000;

static std::array<float, NumParams> defaults() { return presetValues (Preset { "", "", {} }); }
static void setAll (Engine& e, const std::array<float, NumParams>& v) { for (int i = 0; i < NumParams; ++i) e.setParam (i, v[(size_t) i]); }

static void init (Engine& e, const std::array<float, NumParams>& v)
{
    setAll (e, v);
    e.prepare (fs, 256);
}

// Runs a signal through the engine in blocks of 256, advancing the transport if it plays.
static std::vector<float> run (Engine& e, const std::vector<float>& inL, const std::vector<float>* inR = nullptr,
                               std::vector<float>* outR = nullptr, Transport* tr = nullptr)
{
    std::vector<float> l = inL, r = inR ? *inR : inL;
    for (size_t pos = 0; pos < l.size(); pos += 256)
    {
        const int n = (int) std::min<size_t> (256, l.size() - pos);
        if (tr) e.setTransport (*tr);
        e.process (l.data() + pos, r.data() + pos, l.data() + pos, r.data() + pos, n);
        if (tr) tr->ppq += n * tr->bpm / 60.0 / fs;
    }
    if (outR) *outR = r;
    return l;
}

static std::vector<float> sine (double freq, double peakDb, double seconds)
{
    std::vector<float> x ((size_t) (seconds * fs));
    const double a = dbToGain (peakDb);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (2 * kPi * freq * (double) i / fs));
    return x;
}

static std::vector<float> dc (double v, double seconds) { return std::vector<float> ((size_t) (seconds * fs), (float) v); }

static double rms (const std::vector<float>& x, size_t from, size_t to)
{
    double s = 0; size_t n = 0;
    for (size_t i = from; i < to && i < x.size(); ++i) { s += (double) x[i] * x[i]; ++n; }
    return std::sqrt (s / std::max<size_t> (1, n));
}

static double rmsDb (const std::vector<float>& x, size_t from, size_t to) { return gainToDb (rms (x, from, to) * std::sqrt (2.0)); }

static size_t at (double seconds) { return (size_t) (seconds * fs); }

int main()
{
    // ---- parameter table
    {
        const auto* d = paramDefs();
        std::set<std::string> ids;
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (d[i].min < d[i].max, "%s range", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "%s default out of range", d[i].id);
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex %s", d[i].id);
            if (d[i].kind == Kind::Choice)
            {
                int n = 1; for (const char* c = d[i].choices; *c; ++c) if (*c == '|') ++n;
                CHECK ((int) d[i].max == n - 1, "%s choices %d vs max %g", d[i].id, n, d[i].max);
            }
        }
        CHECK (paramIndex ("nope") == -1, "unknown id");
    }

    // ---- presets: unique names, known ids, values in range, banks known
    {
        std::set<std::string> names;
        std::set<std::string> banks (presetBanks().begin(), presetBanks().end());
        CHECK (factoryPresets().size() >= 16, "only %d presets", (int) factoryPresets().size());
        for (const auto& p : factoryPresets())
        {
            CHECK (names.insert (p.name).second, "duplicate preset %s", p.name.c_str());
            CHECK (banks.count (p.bank) == 1, "preset %s has unknown bank", p.name.c_str());
            for (const auto& kv : p.values)
            {
                const int idx = paramIndex (kv.first.c_str());
                CHECK (idx >= 0, "preset %s: unknown id %s", p.name.c_str(), kv.first.c_str());
                if (idx >= 0) CHECK (kv.second >= paramDefs()[idx].min && kv.second <= paramDefs()[idx].max, "preset %s: %s out of range", p.name.c_str(), kv.first.c_str());
            }
        }
    }

    // ---- isolator sums flat: with every band at 0 dB the strip has flat magnitude (all-pass)
    {
        auto v = defaults(); v[SubOn] = 0;
        for (double f : { 40.0, 120.0, 250.0, 700.0, 2500.0, 6000.0, 15000.0 })
        {
            Engine e; init (e, v);
            const auto y = run (e, sine (f, -6, 1.0));
            const double db = rmsDb (y, at (0.5), at (1.0));
            CHECK (std::fabs (db + 6.0) < 0.1, "flat at %g Hz: %.3f dB (want -6)", f, db);
        }
    }

    // ---- kills: each kill takes its band down by more than 60 dB and leaves the others alone
    {
        struct Case { int kill; double killedHz, keptHz; };
        for (const Case& c : { Case { LowKill, 60, 5000 }, Case { MidKill, 800, 60 }, Case { HighKill, 9000, 800 } })
        {
            auto v = defaults(); v[SubOn] = 0; v[(size_t) c.kill] = 1;
            Engine e1; init (e1, v);
            const auto killed = run (e1, sine (c.killedHz, -6, 1.0));
            const double kdb = rmsDb (killed, at (0.5), at (1.0));
            CHECK (kdb < -66.0, "%s at %g Hz only down to %.1f dB", paramDefs()[c.kill].id, c.killedHz, kdb);
            Engine e2; init (e2, v);
            const auto kept = run (e2, sine (c.keptHz, -6, 1.0));
            const double pdb = rmsDb (kept, at (0.5), at (1.0));
            CHECK (std::fabs (pdb + 6.0) < 0.6, "%s changed %g Hz: %.2f dB", paramDefs()[c.kill].id, c.keptHz, pdb);
        }
        // a band knob at its floor is a full cut too
        auto v = defaults(); v[SubOn] = 0; v[LowGain] = kBandFloorDb;
        Engine e; init (e, v);
        const double db = rmsDb (run (e, sine (60, -6, 1.0)), at (0.5), at (1.0));
        CHECK (db < -66.0, "low knob at floor: %.1f dB", db);
        // and +6 dB is +6 dB
        v[LowGain] = 6;
        Engine e3; init (e3, v);
        const double up = rmsDb (run (e3, sine (40, -12, 1.0)), at (0.5), at (1.0));
        CHECK (std::fabs (up + 6.0) < 0.5, "low +6 dB at 40 Hz: %.2f dB (want -6)", up);
    }

    // ---- kill switching does not click: the gain change is spread over Kill Time
    {
        auto v = defaults(); v[SubOn] = 0; v[KillTime] = 5;
        Engine e; init (e, v);
        const auto x = sine (60, -6, 0.6);
        std::vector<float> l = x, r = x;
        double maxStep = 0, prev = 0;
        for (size_t pos = 0; pos < l.size(); pos += 256)
        {
            if (pos >= at (0.3)) e.setParam (LowKill, 1);
            e.process (l.data() + pos, r.data() + pos, l.data() + pos, r.data() + pos, (int) std::min<size_t> (256, l.size() - pos));
            for (size_t i = pos; i < pos + 256 && i < l.size(); ++i)
            {
                if (i > at (0.1)) maxStep = std::max (maxStep, std::fabs (l[i] - prev));
                prev = l[i];
            }
        }
        const double sineStep = 2 * kPi * 60 / fs * dbToGain (-6);   // largest step of the sine itself
        CHECK (maxStep < sineStep * 1.5, "kill click: step %.5f vs sine %.5f", maxStep, sineStep);
        CHECK (rmsDb (l, at (0.45), at (0.6)) < -60.0, "kill did not finish");
    }

    // ---- sweep filter: left is low-pass, right is high-pass, centre is clean
    {
        CHECK (Engine::lowpassHz (0) == 20000.0 && Engine::highpassHz (0) == 20.0, "centre cutoffs");
        CHECK (std::fabs (Engine::lowpassHz (-1) - 80.0) < 0.01, "full left %g", Engine::lowpassHz (-1));
        CHECK (std::fabs (Engine::highpassHz (1) - 8000.0) < 0.01, "full right %g", Engine::highpassHz (1));
        CHECK (Engine::lowpassHz (-0.5) < Engine::lowpassHz (-0.3), "low-pass falls as the knob goes left");
        CHECK (Engine::highpassHz (0.5) > Engine::highpassHz (0.3), "high-pass rises as the knob goes right");

        auto v = defaults(); v[SubOn] = 0; v[Resonance] = 0;
        v[Sweep] = -0.8f;   // low-pass around 200 Hz
        Engine e1; init (e1, v);
        CHECK (rmsDb (run (e1, sine (4000, -6, 0.6)), at (0.3), at (0.6)) < -40.0, "low-pass lets 4 kHz through");
        Engine e2; init (e2, v);
        CHECK (rmsDb (run (e2, sine (50, -6, 0.6)), at (0.3), at (0.6)) > -7.0, "low-pass cuts 50 Hz");
        v[Sweep] = 0.8f;    // high-pass around 2.4 kHz
        Engine e3; init (e3, v);
        CHECK (rmsDb (run (e3, sine (100, -6, 0.6)), at (0.3), at (0.6)) < -40.0, "high-pass lets 100 Hz through");
        Engine e4; init (e4, v);
        CHECK (rmsDb (run (e4, sine (12000, -6, 0.6)), at (0.3), at (0.6)) > -7.0, "high-pass cuts 12 kHz");

        // a full sweep under resonance stays bounded and finite
        v[Sweep] = 0; v[Resonance] = 1;
        Engine e5; init (e5, v);
        auto x = sine (220, -6, 2.0);
        std::vector<float> l = x, r = x;
        double pk = 0;
        for (size_t pos = 0; pos < l.size(); pos += 256)
        {
            e5.setParam (Sweep, (float) std::sin (2 * kPi * (double) pos / (double) l.size()));
            e5.process (l.data() + pos, r.data() + pos, l.data() + pos, r.data() + pos, (int) std::min<size_t> (256, l.size() - pos));
        }
        bool finite = true;
        for (float s : l) { finite = finite && std::isfinite (s); pk = std::max (pk, (double) std::fabs (s)); }
        CHECK (finite && pk < 4.0, "resonant sweep peak %.2f", pk);
    }

    // ---- drop: fades out in Drop Fade, back in the same way
    {
        auto v = defaults(); v[SubOn] = 0; v[DropFade] = 500;
        Engine e; init (e, v);
        auto x = dc (0.5, 2.0);
        std::vector<float> l = x, r = x;
        for (size_t pos = 0; pos < l.size(); pos += 256)
        {
            e.setParam (DropOn, pos >= at (0.2) && pos < at (1.2) ? 1.0f : 0.0f);
            e.process (l.data() + pos, r.data() + pos, l.data() + pos, r.data() + pos, (int) std::min<size_t> (256, l.size() - pos));
        }
        // the isolator high-passes nothing (LR4 low-pass keeps DC), so DC passes at 0.5
        CHECK (std::fabs (l[at (0.19)] - 0.5f) < 0.01f, "before the drop %.3f", l[at (0.19)]);
        const double half = l[at (0.2) + at (0.25)] / 0.5;   // halfway: equal-power -3 dB
        CHECK (std::fabs (half - std::cos (kPi / 4)) < 0.03, "halfway through the fade %.3f", half);
        CHECK (std::fabs (l[at (0.75)]) < 1.0e-3f, "dropped %.4f", l[at (0.75)]);
        CHECK (std::fabs (l[at (1.9)] - 0.5f) < 0.01f, "dropped back in %.3f", l[at (1.9)]);
    }

    // ---- drop targets: Keep Lows keeps the bass, Lows Only drops only the bass
    {
        for (int target : { 1, 2 })
        {
            auto v = defaults(); v[SubOn] = 0; v[DropOn] = 1; v[DropTarget] = (float) target;
            Engine lowE, highE; init (lowE, v); init (highE, v);
            const double lowDb = rmsDb (run (lowE, sine (50, -6, 0.8)), at (0.5), at (0.8));
            const double highDb = rmsDb (run (highE, sine (5000, -6, 0.8)), at (0.5), at (0.8));
            if (target == 1) { CHECK (lowDb > -7.0 && highDb < -60.0, "Keep Lows: low %.1f high %.1f", lowDb, highDb); }
            else             { CHECK (lowDb < -60.0 && highDb > -7.0, "Lows Only: low %.1f high %.1f", lowDb, highDb); }
        }
    }

    // ---- drop sync: a 1/4 fade at 120 BPM lasts 0.5 s
    {
        auto v = defaults(); v[SubOn] = 0; v[DropSync] = 3;
        Engine e; init (e, v);
        Transport tr; tr.bpm = 120;
        e.setTransport (tr);
        e.setParam (DropOn, 1);
        run (e, dc (0.5, 0.25), nullptr, nullptr, &tr);
        CHECK (std::fabs (e.dropAmount() - 0.5) < 0.02, "1/4 sync fade at 0.25 s: %.3f", e.dropAmount());
    }

    // ---- quantised drop waits for the next bar while the host plays
    {
        auto v = defaults(); v[SubOn] = 0; v[DropQuant] = 2; v[DropFade] = 0;
        Engine e; init (e, v);
        Transport tr; tr.playing = true; tr.hasPpq = true; tr.bpm = 120; tr.ppq = 1.0; tr.beatsPerBar = 4;
        run (e, dc (0.5, 0.1), nullptr, nullptr, &tr);   // ppq now ~1.2
        e.setParam (DropOn, 1);
        // the next bar is ppq 4, which is (4 - 1.2) beats = 1.4 s away at 120 BPM
        const auto y = run (e, dc (0.5, 2.0), nullptr, nullptr, &tr);
        CHECK (std::fabs (y[at (1.3)] - 0.5f) < 0.01f, "dropped before the bar: %.3f", y[at (1.3)]);
        CHECK (std::fabs (y[at (1.45)]) < 1.0e-3f, "not dropped after the bar: %.3f", y[at (1.45)]);

        // cancelling before the bar leaves the track playing
        Engine e2; init (e2, v);
        Transport t2 = tr; t2.ppq = 1.0;
        e2.setParam (DropOn, 1);
        run (e2, dc (0.5, 0.2), nullptr, nullptr, &t2);
        e2.setParam (DropOn, 0);
        const auto y2 = run (e2, dc (0.5, 2.0), nullptr, nullptr, &t2);
        CHECK (std::fabs (y2.back() - 0.5f) < 0.01f && ! e2.dropPending(), "cancelled drop still landed");
    }

    // ---- stutter gate: 1/16 at 120 BPM opens for the first half of every 125 ms step
    {
        auto v = defaults(); v[SubOn] = 0; v[StutOn] = 1; v[StutRate] = 3; v[StutDuty] = 0.5f; v[StutDepth] = 1; v[StutSmooth] = 0;
        Engine e; init (e, v);
        Transport tr; tr.playing = true; tr.hasPpq = true; tr.bpm = 120; tr.ppq = 0;
        const auto y = run (e, dc (0.5, 1.0), nullptr, nullptr, &tr);
        for (int step = 2; step < 7; ++step)
        {
            const double t0 = step * 0.125;
            CHECK (std::fabs (y[at (t0 + 0.03)] - 0.5f) < 0.01f, "gate closed in step %d: %.3f", step, y[at (t0 + 0.03)]);
            CHECK (std::fabs (y[at (t0 + 0.09)]) < 1.0e-3f, "gate open in step %d off part: %.3f", step, y[at (t0 + 0.09)]);
        }
        // partial depth leaves the off part at (1 - depth)
        v[StutDepth] = 0.5f;
        Engine e2; init (e2, v);
        Transport t2; t2.playing = true; t2.hasPpq = true; t2.bpm = 120;
        const auto y2 = run (e2, dc (0.5, 0.5), nullptr, nullptr, &t2);
        CHECK (std::fabs (y2[at (0.375 + 0.09)] - 0.25f) < 0.01f, "half depth: %.3f", y2[at (0.375 + 0.09)]);
    }

    // ---- mono sub: an out-of-phase 50 Hz cancels (it is now mono); out-of-phase 3 kHz stays wide
    {
        auto v = defaults(); v[SubOn] = 1; v[SubFreq] = 120;
        for (double f : { 50.0, 3000.0 })
        {
            Engine e; init (e, v);
            const auto x = sine (f, -6, 0.8);
            std::vector<float> neg (x.size());
            for (size_t i = 0; i < x.size(); ++i) neg[i] = -x[i];
            std::vector<float> outR;
            const auto outL = run (e, x, &neg, &outR);
            const double db = rmsDb (outL, at (0.5), at (0.8));
            if (f < 100) { CHECK (db < -30.0, "50 Hz side not mono: %.1f dB", db); }
            else { CHECK (std::fabs (db + 6.0) < 0.3, "3 kHz side changed: %.2f dB", db); }
        }
        // in-phase lows are untouched
        Engine e; init (e, v);
        const double db = rmsDb (run (e, sine (50, -6, 0.8)), at (0.5), at (0.8));
        CHECK (std::fabs (db + 6.0) < 0.1, "mono 50 Hz changed by mono sub: %.2f dB", db);
    }

    // ---- every preset is stable on noise and a sine sweep
    {
        for (const auto& p : factoryPresets())
        {
            Engine e; init (e, presetValues (p));
            std::vector<float> x (at (1.0));
            unsigned s = 1234;
            for (size_t i = 0; i < x.size(); ++i)
            {
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                x[i] = (float) (0.3 * ((s >> 8) / 8388608.0 - 1.0) + 0.3 * std::sin (2 * kPi * (50 + 4000 * i / (double) x.size()) * i / fs));
            }
            Transport tr; tr.playing = true; tr.hasPpq = true;
            const auto y = run (e, x, nullptr, nullptr, &tr);
            bool ok = true; double pk = 0;
            for (float v2 : y) { ok = ok && std::isfinite (v2); pk = std::max (pk, (double) std::fabs (v2)); }
            CHECK (ok && pk < 4.0, "preset %s unstable (peak %.2f)", p.name.c_str(), pk);
        }
    }

    // ---- CPU: 10 s of stereo audio with everything moving in well under real time
    {
        auto v = defaults(); v[StutOn] = 1; v[Sweep] = -0.5f; v[Resonance] = 0.6f;
        Engine e; init (e, v);
        std::vector<float> l = sine (440, -6, 10.0), r = l;
        const auto t0 = std::chrono::steady_clock::now();
        for (size_t pos = 0; pos < l.size(); pos += 256)
        {
            e.setParam (Sweep, (float) std::sin ((double) pos * 1.0e-5));
            e.process (l.data() + pos, r.data() + pos, l.data() + pos, r.data() + pos, (int) std::min<size_t> (256, l.size() - pos));
        }
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("CPU: 10 s of audio in %.3f s (%.1f%% of real time)\n", sec, sec * 10.0);
        CHECK (sec < 2.0, "too slow: %.2f s", sec);
    }

    if (failures == 0) std::printf ("All engine tests passed.\n");
    return failures == 0 ? 0 : 1;
}
