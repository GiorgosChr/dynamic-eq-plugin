# Dynamic EQ (dynamic-eq-plugin)

12-band equaliser whose bands move with the signal. One of nine plugins built on [plugin-core](https://github.com/GiorgosChr/plugin-core); the collection, development guides and Claude Code skills are in [plugins](https://github.com/GiorgosChr/plugins).

Keep this file, `docs/manual.md` and `docs/dsp.md` in step with the code. `docs/test-results.md`, `docs/parameters.md` and `docs/screenshot.png` are generated; never edit them by hand.

## Architecture

| File | Contents |
|---|---|
| `source/Processor.h`, `.cpp` | parameters, presets, mapping to the shared EqEngine |
| `source/Editor.h`, `.cpp` | graph with live curve, band panel |
| `tests/Tests.cpp` | Plugin-specific measurements, screenshot settings, list of transparent settings |
| `CMakeLists.txt` | One `pc_add_plugin` call |
| `libs/plugin-core` | Submodule: DSP, `PluginBase`, UI kit, test harness, `pc_add_plugin` |
| `libs/JUCE` | Submodule, pinned to 9.0.7 |

`Processor` derives from `pc::PluginBase` and overrides `prepare`, `clear`, `render`, `latency`, `maxLatency` and `createEditor`. The base class handles buses, state, presets, undo, A/B, bypass, metering and the 64-sample grid. `render()` works in place on at most 64 samples of 64-bit audio.

The plugin has an optional stereo sidechain bus; `render()` receives it as the second argument, or null when the host leaves it unconnected.

Parameters are declared in `layout()` at the top of `Processor.cpp` and read through `pc::ParamRef`. **IDs and choice orders are part of saved projects: append, never rename or reorder.** The plugin code `Dyeq` and manufacturer code `Gchr` must not change either.

`Editor` derives from `pc::EditorBase`. Its constructor must call `open()` as the last statement.

## DSP

### Band structure

Bands use the same matched state-variable filters as the [Equalizer](https://github.com/GiorgosChr/equalizer-plugin). A dynamic band adds:

1. a detector filter: band pass for a bell, high cut or low cut for the shelves, second order;
2. a peak detector (5 ms fall) and the soft-knee curve of Giannoulis, Massberg and Reiss (JAES 2012) with a 6 dB knee;
3. attack and release smoothing of the gain in decibels.

The band's gain is `gain + range * reduction / |range|`, so a positive range boosts by the amount a compressor would have cut.

### Redesign

Every 16 samples a moving band is redesigned from its momentary gain, and the filter interpolates linearly, sample by sample, to the new coefficients. The state-variable form stays stable under such modulation. A band at rest with 0 dB is an exact wire.

Bands are in series. The detector of band *n* hears the output of band *n-1*, as if separate plugins were chained; with an external key all bands hear the unprocessed key.

## Technical decisions

- Zero latency only: a linear-phase dynamic EQ would need short kernels redesigned per block, with audible stepping or long latency.
- The dynamic path redesigns true filters instead of mixing a band-passed copy, so the shape at every moment is a proper bell or shelf.
- Nothing from ZL-Audio's (A)GPL code is reused, so that this source can be MIT.

## Dependencies

JUCE 9.0.7 (AGPLv3 or commercial) and plugin-core (MIT, includes the Inter typeface under OFL 1.1). See `THIRD_PARTY.md`.

## Build

```sh
git submodule update --init            # not --recursive
cmake -B build && cmake --build build --config Release --parallel
```

When the plugin is part of the `plugins` workspace, that build supplies JUCE and plugin-core, and the submodules here stay empty.

## Testing

```sh
./build/dynamic-eq-plugin-tests                       # all cases, each in its own process; CPU cases last, alone
./build/dynamic-eq-plugin-tests --filter=CPU          # cases whose name contains the text
./build/dynamic-eq-plugin-tests --no-timing           # on shared machines: CPU figures without limits
./build/dynamic-eq-plugin-tests --report=docs/test-results.md
./build/dynamic-eq-plugin-tests --parameters=docs/parameters.md
./build/dynamic-eq-plugin-tests --screenshot=docs/screenshot.png
PC_RECORDINGS=~/some/audio ./build/dynamic-eq-plugin-tests     # adds real recordings, every preset
```

A failing measurement is a bug until proven otherwise: fix the code, or show that the expectation was wrong and write down why. Do not widen a limit to make a test pass.

## Actual results

2026-12-30, Apple Silicon, macOS: **84 of 84 checks passed**. pluginval 1.0.4 (VST3, strictness 10) and `auval -strict` (AU) passed. Selected figures; the full list is in `docs/test-results.md`:

| Measurement | Result |
|---|---|
| 1000 Hz bell, threshold -30, 4:1, range -12: gain at -20 dBFS | -7.480 dB |
| Attack 5 ms: time to 63 % of the reduction | 5.146 ms |
| 100 Hz tone, 12 dB dynamic cut: THD+N | -242.932 dB |
| Loud key pulls the band down by its range | -12.000 dB |
| Stereo, 48 kHz: share of one core | 2.033 % |
| default settings, stereo, 48 kHz: share of one core | 0.048 % |
| default settings, stereo, 192 kHz: share of one core | 0.196 % |

## Known issues

- Bands are detected in series, so an early band influences what later ones hear.
- Very fast attack with a high-Q band at low frequency produces modulation sidebands, as in any dynamic filter. Measured in "Modulation noise".
- Binaries are not signed or notarised.

## Development history

- 1.0.0 (December 2026): first version.

## Future tasks

- Relative threshold (band against broadband level)
- Per-band sidechain filter override
