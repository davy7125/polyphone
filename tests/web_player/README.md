# Tests of the web player

The web player (`sources/web_player`) must sound as the synth core compiled natively. Each case of `cases/` is played
twice, block after block of 128 frames, with the same calls of the API:

- by `native_driver.cpp`, linked with `sources/web_player/webplayer.cpp` and the synth core compiled natively;
- by `node_driver.mjs`, which runs the worklet `polyphone_player_worklet.js` and its module `polyphone_player.wasm` as a
  browser does: the worklet is evaluated in a context that only has what an `AudioWorkletGlobalScope` has (no
  `performance`, no `TextDecoder`), and its processor receives the messages of the page before each block.

The files are read progressively by both, with the budgets of the worklet (read in its code by `run.sh`), and the synth
is offline (the rendering does not depend on the speed of the computer). The renderings (stereo 32-bit float wav) are
compared by `tests/render/compare.py`.

## Usage

Build the module (see `sources/web_player/README.md`) and the native driver:

```bash
cmake -S tests/web_player -B build/web_player_tests && cmake --build build/web_player_tests
source ~/emsdk/emsdk_env.sh # node
tests/web_player/run.sh build/web_player build/web_player_tests/web_player_native <soundfont directory> ~/web-player-render
```

The soundfont directory is the one of the rendering tests (`tests/render/README.md`): `FluidR3_GM.sf2`, `TimGM6mb.sf2`,
`polyphone-test.sf2`, `polyphone-test-dmod.sf2` and `polyphone-test.sfe` (written by `run.sh` if they are missing), plus `TimGM6mb.sf3`, written
by Polyphone:

```bash
QT_QPA_PLATFORM=offscreen polyphone --convert sf3 TimGM6mb.sf2 -d <soundfont directory> -o TimGM6mb.sf3
```

## Cases

A case names its soundfont on its first line (`# soundfont: <file>`), then has settings and events, `#` starting a
comment: `samplerate <Hz>` (48000 by default), `blocks <number of blocks of 128 frames>`, `realtime <0 or 1>` (0 by
default), then events `<block> <command> <arguments>`, sent before the block: `load <file>`, `on <key> <velocity>`,
`off <key>`, `alloff`, `gain <dB>`.

| Case | What it covers |
|---|---|
| `polyphone_test` | 24-bit samples, a stereo pair, the loops, velocity layers, a modulator |
| `polyphone_test_dmod` | default modulators of the soundfont (DMOD), at 44100 Hz |
| `fluidr3_sf2` | a large file (148 MB, about 500 MB of memory) |
| `timgm6mb_sf3` | samples compressed with Ogg Vorbis, notes played while the file is loading |
| `sfe` | an SFe soundfont |
| `replace` | a soundfont replaced while notes are held, the gain changed |

## Results and thresholds

The sf2 files must give the same rendering at -100 dBFS. Results of 2026-12-01 (Emscripten 7.0.1, GCC of the system):
from -122.9 to -135.0 dBFS (max difference), -143.8 to -158.7 dBFS (rms).

The sf3 files are compared at **-90 dBFS**: their samples are decoded by libvorbis, which computes with floats, and the
module and the native driver do not use the same build of it. The decoded 16-bit values differ by one least significant
bit at times, whatever the synth: on the 2 865 528 values of `TimGM6mb.sf3` decoded by `Sf2Reader::decompress`, 1580
differ (by 1) between the wasm module and the libvorbis 1.3.7 of the system (built with `-ffast-math`), 887 when the
native code is built from the same sources as the port of Emscripten. The rendering of `timgm6mb_sf3` differs by
-93.7 dBFS (rms -127.7 dBFS) with the libvorbis of the system, by -96.2 dBFS (rms -133.5 dBFS) with these sources: one
least significant bit of a 16-bit value is -90.3 dBFS before the attenuation of the preset. To build the native driver
with the sources of the port (after a first build of the module, which downloads them):

```bash
cmake -S tests/web_player -B build/web_player_tests_portvorbis \
    -DWEB_PLAYER_VORBIS_SOURCES=$HOME/emsdk/upstream/emscripten/cache/ports/vorbis/libvorbis-1.3.7
cmake --build build/web_player_tests_portvorbis
```

## Measuring the reading

```bash
node tests/web_player/measure_load.mjs build/web_player/polyphone_player.wasm sources/web_player/polyphone_player_worklet.js <file>...
```

prints, for each file, the duration of a reading at once (`pp_load`) and of a progressive reading with the budgets of the
worklet (number of blocks, the longest one). The figures are in `sources/web_player/README.md`.
