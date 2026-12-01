// Factory presets. Each preset lists only what differs from the parameter defaults.
//
// Choice indices, for reference:
//   drop_target: 0 All, 1 Keep Lows, 2 Lows Only
//   drop_sync:   0 Free, 1 1/16, 2 1/8, 3 1/4, 4 1/2, 5 1 Bar, 6 2 Bars, 7 4 Bars
//   drop_quant:  0 Off, 1 Beat, 2 Bar
//   stut_rate:   0 1/4, 1 1/8, 2 1/8T, 3 1/16, 4 1/16T, 5 1/32
#include "Engine.h"
#include <cstring>

namespace mm
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

namespace
{
const char* const kInit = "Init";
const char* const kDub = "Dub Mixing";
const char* const kDrops = "Drops";
const char* const kStutter = "Stutter";
const char* const kSweep = "Sweeps";

std::vector<Preset> build()
{
    return {
        { "Clean Strip", kInit, {} },
        { "Full Kills Ready", kInit, { {"kill_time",3} } },

        // ------------------------------------------------------------ Dub mixing
        { "Riddim Desk", kDub, { {"low_x",220}, {"high_x",2800}, {"kill_time",8}, {"drop_quant",2}, {"drop_sync",5} } },
        { "Bass And Drum Only", kDub, { {"mid_kill",1}, {"kill_time",15} } },
        { "Skank Out", kDub, { {"high_kill",1}, {"high_x",1800}, {"kill_time",10} } },
        { "Warm Low Mid", kDub, { {"low_gain",2}, {"mid_gain",-3}, {"high_gain",-6}, {"sweep",-0.25f}, {"resonance",0.2f} } },
        { "Sound System Mono", kDub, { {"sub_freq",180}, {"low_gain",1.5f} } },

        // ------------------------------------------------------------ Drops
        { "Riddim Drop (Keep Bass)", kDrops, { {"drop_target",1}, {"drop_fade",120}, {"drop_quant",2} } },
        { "Bass Drop Bar", kDrops, { {"drop_target",2}, {"drop_sync",5}, {"drop_quant",2} } },
        { "Slow Fade 4 Bars", kDrops, { {"drop_sync",7}, {"drop_quant",2} } },
        { "Hard Cut On Beat", kDrops, { {"drop_fade",0}, {"drop_quant",1} } },
        { "Half Bar Swell", kDrops, { {"drop_target",1}, {"drop_sync",4}, {"drop_quant",1} } },

        // ------------------------------------------------------------ Stutter
        { "Sixteenth Chop", kStutter, { {"stut_on",1}, {"stut_rate",3}, {"stut_duty",0.5f}, {"stut_smooth",0.2f} } },
        { "Triplet Skank", kStutter, { {"stut_on",1}, {"stut_rate",2}, {"stut_duty",0.35f}, {"stut_smooth",0.35f} } },
        { "Soft Pulse", kStutter, { {"stut_on",1}, {"stut_rate",1}, {"stut_depth",0.6f}, {"stut_duty",0.6f}, {"stut_smooth",0.8f} } },
        { "Roll 32", kStutter, { {"stut_on",1}, {"stut_rate",5}, {"stut_duty",0.45f}, {"stut_smooth",0.1f} } },

        // ------------------------------------------------------------ Sweeps
        { "Underwater", kSweep, { {"sweep",-0.7f}, {"resonance",0.45f} } },
        { "Telephone Dub", kSweep, { {"sweep",0.55f}, {"resonance",0.35f}, {"low_kill",1} } },
        { "Resonant Ride", kSweep, { {"sweep",-0.4f}, {"resonance",0.75f} } },
        { "Thin Air", kSweep, { {"sweep",0.35f}, {"resonance",0.15f}, {"sub_on",0} } },
    };
}
} // namespace

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = build();
    return list;
}

const std::vector<std::string>& presetBanks()
{
    static const std::vector<std::string> banks { kInit, kDub, kDrops, kStutter, kSweep };
    return banks;
}

std::array<float, NumParams> presetValues (const Preset& p)
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    for (const auto& kv : p.values)
    {
        const int idx = paramIndex (kv.first.c_str());
        if (idx >= 0) v[(size_t) idx] = kv.second;
    }
    return v;
}
} // namespace mm
