# Mutiny Mixer (working name)

A channel strip for live dub-style mixing (VST3, AU on macOS, Standalone). Put it on each track of a
riddim and play the mix: kill the lows, mids or highs, sweep one filter knob from low-pass to
high-pass, drop the track out and back in on the bar, chop it with a tempo-synced stutter gate, and
keep the sub mono the whole time. See [docs/DESIGN.md](docs/DESIGN.md).

![Mutiny Mixer](docs/screenshots/0_SoundSystem.png)

![Themes](docs/screenshots/themes.png)

## Controls

| Section | Controls |
|---|---|
| Input | Input gain, **Mono Sub** pad, Mono Below (40 to 250 Hz) |
| Isolator | Low, Mid and High gain (-40 dB is a full cut, up to +6 dB), a **Kill** pad per band, Low/Mid and Mid/High crossover, Kill Time (1 to 200 ms) |
| Filter | One-knob **Sweep** (left: low-pass from 20 kHz down to 80 Hz, right: high-pass from 20 Hz up to 8 kHz, middle: off), Resonance |
| Stutter | **Stutter** pad, Rate (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32), Depth, Length, Smooth; a gate light |
| Drop | **Drop** pad (shows the fade and blinks while it waits), Fade (0 to 4 s), Sync (Free or 1/16 to 4 bars), Target (All, Keep Lows, Lows Only), On Next (Off, Beat, Bar) |
| Output | Output gain, output meter |
| Header | Presets (20 factory in 5 banks, plus user presets), **Pads: Latch / Momentary**, Theme |

**Pads.** In Latch mode a click toggles a pad. In Momentary mode a pad is on only while you hold it,
which is how a dub engineer rides the kills and the drop. Shift-click does the other one. All pads
are normal parameters, so they can be automated or mapped to a MIDI controller in the DAW.

**Drop.** With On Next set to Beat or Bar, a drop waits for the next beat or bar while the host plays
(the pad blinks), and so does the drop-in. Pressing again before it lands cancels it. Keep Lows drops
everything but the bass; Lows Only drops just the bass.

The strip has no latency. Double-click any knob to reset it.

## Installers (Mac and Windows)

Every push to GitHub builds both installers in GitHub Actions (`.github/workflows/build.yml`), after
the engine tests pass. Download them from the run's **Artifacts**; each build of `main` also
publishes them on a Release page.

| File | Who it's for | What it installs |
|---|---|---|
| `MutinyMixer-<ver>-macOS.pkg` | macOS 11+, Intel and Apple Silicon | VST3, AU, Standalone app |
| `MutinyMixer-<ver>-Windows-Setup.exe` | Windows 10/11, 64-bit | VST3 into `C:\Program Files\Common Files\VST3`, Standalone app |

The builds aren't code-signed yet: on Mac right-click the .pkg and choose **Open**; on Windows click
**More info > Run anyway**.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure  # engine tests
```

macOS builds target macOS 11+ universal (Intel + Apple Silicon). No AVX2 or other `-march` flags
are used; the DSP is scalar C++. Windows builds use the static runtime. Linux needs
`libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype-dev
libfontconfig1-dev libgl1-mesa-dev`.

`-DMUTINYMIXER_BUILD_SNAPSHOTS=ON` builds `mutinymixer_snapshots <dir>`, which smoke-tests the
processor and renders the editor in every theme (`xvfb-run` on a headless Linux box).

## Layout

```
Source/engine   plain C++17, no JUCE: filters, the strip engine, parameter table, presets
Source/plugin   JUCE processor (parameters built from the engine's table), editor, pads and themes
tests/          engine tests (run by ctest and in CI)
tools/          screenshot renderer and smoke test
```

User presets are `.mmpreset` files in `~/Library/Application Support/Mutiny Mixer/Presets` (macOS)
or `%APPDATA%\Mutiny Mixer\Presets` (Windows).
