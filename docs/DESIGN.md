# Mutiny Mixer (working name): design notes

A dub-style performance channel strip: isolator kills, a one-knob sweep filter, drop-out and
drop-in with a fade, a tempo-synced stutter gate and mono sub protection. JUCE 8 + CMake, VST3 + AU
+ Standalone, macOS 11+ universal (scalar C++, no `-march`) and Windows (static CRT). Effect only, no
MIDI, zero latency.

## Signal flow

```
in -> Input -> Mono Sub -> Isolator (Low / Mid / High, kills, drop) -> Sweep filter -> Stutter gate -> Output -> out
```

**Mono Sub.** The side signal (L - R) goes through a 4th-order Linkwitz-Riley high-pass at Mono
Below, so everything under it is mono and everything above keeps its width. Mid (L + R) is not
touched, so a mono source passes unchanged. Switching it crossfades over 30 ms.

**Isolator.** Two 8th-order Linkwitz-Riley crossovers (48 dB/oct) split the signal into three bands:
Low/Mid first, then Mid/High on the upper part. The low band goes through the Mid/High crossover's
all-pass so the three bands stay in phase, and with every band at 0 dB the strip has flat magnitude
(within 0.1 dB, tested from 40 Hz to 15 kHz). The steep slopes are what make a kill sound like a
kill: a killed band is more than 66 dB down one and a half octaves from the crossover (tested). A
band knob at its floor (-40 dB) is a full cut, like a DJ isolator. Gain changes and kills move
through a one-pole smoother set by Kill Time (5 ms by default), so a kill never clicks (tested by
the largest sample-to-sample step while killing a sine).

**Sweep filter.** A low-pass and a high-pass topology-preserving state-variable filter in series,
both always running so moving across the centre never jumps. Left of centre the low-pass falls
exponentially from 20 kHz to 80 Hz; right of centre the high-pass rises from 20 Hz to 8 kHz. Inside
the centre dead zone (+-2%) the filter crossfades to the dry signal, so the middle is truly off.
Resonance sets Q from 0.5 to 10 on the side in use (the other stays Butterworth), with a little level
compensation. The cutoff is recomputed every sample from a smoothed knob, so automation sweeps are
smooth.

**Drop.** The drop moves a position between 0 (playing) and 1 (dropped) at a constant rate, so a
fade takes Fade milliseconds, or a musical length when Sync is set (1/16 to 4 bars at the host
tempo). The gain is an equal-power curve (cos), so halfway through it is -3 dB. Target picks which
bands it acts on: All, Keep Lows (mids and highs drop, the bass stays), or Lows Only. With On Next set
to Beat or Bar and the host playing, the change waits for the next beat or bar line (using the host's
bar start and time signature); pressing again before it lands cancels it. When the host is stopped
the drop is immediate.

**Stutter gate.** A gate locked to the host's beat grid (or to an internal clock at the last known
tempo when stopped). Each step of the Rate is open for the first Length of the step, and closed to
(1 - Depth) for the rest. Edges are linear ramps from 0.5 ms to 25 ms (Smooth), never longer than a
quarter of the step. Turning the stutter on or off crossfades over 5 ms.

## Pads, latch and momentary

Mono Sub, the three Kills, Stutter and Drop are Bool parameters drawn as pads. In Latch mode a click
toggles; in Momentary mode the pad is on only while held (shift-click does the opposite of the
mode). Pad presses are sent with begin/end gestures, so a DAW records them as automation.

## Themes

| Theme | Backdrop | Knobs | Pads |
|---|---|---|---|
| Sound System | pebbled tolex, brass lettering | chunky console knobs, coloured caps | bakelite buttons with lit lenses |
| Studio Desk | brushed grey console | chunky console knobs | square push switches with LED strips |
| Dubplate | black vinyl grooves, gold | flat knobs with value arcs | round record-label pads with a fade ring |
| Rave Flyer | neon on purple, perspective grid | flat neon arcs | glowing outlines that flood when on |
| Paper Cut | photocopied paper, black ink | outline ink knobs | hand-inked boxes, cross-hatched when on |

The theme, window size and pad mode are saved with the session.

## Tests

`tests/EngineTests.cpp` (run by ctest and in CI): parameter table and presets, flat isolator, kill
depth and band independence, band floor and +6 dB, click-free kills, sweep direction and cutoff
mapping, a resonant sweep stays bounded, drop fade timing and curve, drop targets, synced fade
length, quantised drop lands on the bar and can be cancelled, stutter gate timing and depth, mono sub
(out-of-phase lows cancel, highs stay wide, mono lows untouched), every preset stable, CPU headroom.
`tools/Snapshots.cpp` also smoke-tests the JUCE processor before rendering the screenshots.
