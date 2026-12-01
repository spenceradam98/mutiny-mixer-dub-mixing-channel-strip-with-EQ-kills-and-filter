// Mutiny Mixer engine: a dub-style performance channel strip.
// Mono sub -> 3-band isolator with kills (and the drop) -> one-knob sweep filter -> stutter gate.
// Plain C++17, no JUCE, so it can be unit tested.
#pragma once

#include "Dsp.h"
#include "Params.h"
#include <atomic>
#include <string>
#include <utility>
#include <vector>

namespace mm
{
// Host transport, read once per block. When the host is not playing the engine runs its own clock
// at `bpm` so the stutter gate still works (and drops are not quantised).
struct Transport
{
    bool playing = false;
    bool hasPpq = false;
    double bpm = 120.0;
    double ppq = 0.0;            // quarter notes at the first sample of the block
    double beatsPerBar = 4.0;
    double barStartPpq = 0.0;    // ppq of the bar the block starts in
};

class Engine
{
public:
    Engine();

    void prepare (double sampleRate, int maxBlock);
    void reset();

    // Parameter values in their natural units (as in the ParamDef table).
    void setParam (int index, float value) { if (index >= 0 && index < NumParams) values[(size_t) index] = value; }
    float getParam (int index) const { return values[(size_t) index]; }
    void setTransport (const Transport& t) { transport = t; }

    // Safe in place (out may equal in).
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples);

    // Sweep knob -> filter cutoffs. Negative is low-pass (20 kHz down to 80 Hz), positive is
    // high-pass (20 Hz up to 8 kHz). Inside +-kDeadZone the filter is bypassed.
    static constexpr double kDeadZone = 0.02;
    static double lowpassHz (double sweep);
    static double highpassHz (double sweep);

    // Drop state for the UI and the tests: 0 = playing, 1 = fully dropped.
    double dropAmount() const { return dropPos; }
    bool dropPending() const { return pendingActive; }

    // Metering for the UI (written on the audio thread, read and reset by the UI).
    std::atomic<float> inPeak { 0 }, outPeak { 0 }, gate { 1 }, drop { 0 };
    std::atomic<float> bandPeak[3] {};
    std::atomic<bool> pending { false };

private:
    void updateBlock (int n);
    double nextBoundary (double ppqNow) const;
    double fadeSamples() const;

    double fs = 48000;
    int maxBlock = 512;
    std::array<float, NumParams> values {};
    Transport transport;

    // crossovers (smoothed per sub-block, in log frequency)
    LR8 xLow[2], xHigh[2];   // isolator crossovers, 48 dB/oct
    LR8Allpass lowAp[2];
    LR4 subSplit;            // mono sub: runs on the side signal only
    double lowX = 250, highX = 2500, subX = 120;

    Smoothed inGain, outGain, band[3], subOn, stutOn, dropLowMul, dropUpMul;
    Smoothed sweep, res;

    // sweep filter: low-pass and high-pass in series, both always running
    Svf lpf[2], hpf[2];

    // drop
    bool requested = false, pendingActive = false, pendingState = false, dropState = false;
    double pendingPpq = 0, dropPos = 0;

    // clock + stutter gate
    double clockPpq = 0;
    Slew gateSlew;
};

// ---------------------------------------------------------------- Presets
struct Preset
{
    std::string name;
    std::string bank;
    std::vector<std::pair<std::string, float>> values;   // overrides on top of the parameter defaults
};

const std::vector<Preset>& factoryPresets();
const std::vector<std::string>& presetBanks();

// Full parameter vector for a preset (defaults + overrides).
std::array<float, NumParams> presetValues (const Preset&);
} // namespace mm
