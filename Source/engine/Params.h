// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

namespace mm
{
enum class Kind { Float, Choice, Bool };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value shown at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;
    const char* choices;   // '|' separated, for Choice
};

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
#define MM_PARAMS(X) \
    X (InGain,     "in_gain",     "Input",          Float, -24, 24, 0, 0, "dB", "") \
    X (OutGain,    "out_gain",    "Output",         Float, -24, 24, 0, 0, "dB", "") \
    X (LowGain,    "low_gain",    "Low",            Float, -40, 6, 0, 0, "dBk", "") \
    X (MidGain,    "mid_gain",    "Mid",            Float, -40, 6, 0, 0, "dBk", "") \
    X (HighGain,   "high_gain",   "High",           Float, -40, 6, 0, 0, "dBk", "") \
    X (LowKill,    "low_kill",    "Low Kill",       Bool,   0, 1, 0, 0, "", "") \
    X (MidKill,    "mid_kill",    "Mid Kill",       Bool,   0, 1, 0, 0, "", "") \
    X (HighKill,   "high_kill",   "High Kill",      Bool,   0, 1, 0, 0, "", "") \
    X (LowX,       "low_x",       "Low / Mid",      Float,  60, 600, 250, 200, "Hz", "") \
    X (HighX,      "high_x",      "Mid / High",     Float,  1000, 8000, 2500, 2500, "Hz", "") \
    X (KillTime,   "kill_time",   "Kill Time",      Float,  1, 200, 5, 20, "ms", "") \
    X (Sweep,      "sweep",       "Sweep",          Float,  -1, 1, 0, 0, "sweep", "") \
    X (Resonance,  "resonance",   "Resonance",      Float,  0, 1, 0.3f, 0, "%", "") \
    X (DropOn,     "drop_on",     "Drop",           Bool,   0, 1, 0, 0, "", "") \
    X (DropTarget, "drop_target", "Drop Target",    Choice, 0, 2, 0, 0, "", "All|Keep Lows|Lows Only") \
    X (DropFade,   "drop_fade",   "Drop Fade",      Float,  0, 4000, 250, 400, "ms", "") \
    X (DropSync,   "drop_sync",   "Fade Sync",      Choice, 0, 7, 0, 0, "", "Free|1/16|1/8|1/4|1/2|1 Bar|2 Bars|4 Bars") \
    X (DropQuant,  "drop_quant",  "Drop Quantise",  Choice, 0, 2, 0, 0, "", "Off|Beat|Bar") \
    X (StutOn,     "stut_on",     "Stutter",        Bool,   0, 1, 0, 0, "", "") \
    X (StutRate,   "stut_rate",   "Stutter Rate",   Choice, 0, 5, 3, 0, "", "1/4|1/8|1/8T|1/16|1/16T|1/32") \
    X (StutDepth,  "stut_depth",  "Stutter Depth",  Float,  0, 1, 1, 0, "%", "") \
    X (StutDuty,   "stut_duty",   "Stutter Length", Float,  0.05f, 0.95f, 0.5f, 0, "%", "") \
    X (StutSmooth, "stut_smooth", "Stutter Smooth", Float,  0, 1, 0.25f, 0, "%", "") \
    X (SubOn,      "sub_on",      "Mono Sub",       Bool,   0, 1, 1, 0, "", "") \
    X (SubFreq,    "sub_freq",    "Mono Below",     Float,  40, 250, 120, 0, "Hz", "")

enum P : int
{
#define MM_ENUM(e, ...) e,
    MM_PARAMS (MM_ENUM)
#undef MM_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define MM_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { MM_PARAMS (MM_DEF) };
#undef MM_DEF
    return defs;
}

// Index for an id string, or -1.
int paramIndex (const char* id);

// A band gain at the bottom of its range (-40 dB) is a full cut, like a DJ isolator.
constexpr float kBandFloorDb = -40.0f;

// Values behind the stepped controls.
inline const double* stutterBeats() { static const double v[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 }; return v; }
// Fade lengths in beats for DropSync 1..7 (bars use the host's beats per bar).
inline double dropSyncBeats (int index, double beatsPerBar)
{
    switch (index)
    {
        case 1: return 0.25;
        case 2: return 0.5;
        case 3: return 1.0;
        case 4: return 2.0;
        case 5: return beatsPerBar;
        case 6: return 2.0 * beatsPerBar;
        case 7: return 4.0 * beatsPerBar;
        default: return 0.0;
    }
}
} // namespace mm
