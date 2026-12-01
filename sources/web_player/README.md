# Web player

The synth core of Polyphone (`sources/synth_core`) compiled in WebAssembly, played in a browser by an AudioWorklet: the
website uses it to play the presets of a soundfont on its page. A preset sounds as in the editor and in the plugin: the
file is read by `SynthSoundfontFile` (`Sf2Reader`) and played by `SynthCore` with the settings of the plugin (no effect,
clipping, real time, polyphony of 1024 voices), the notes being MIDI messages of one channel (`MidiProcessor`,
`SynthChannels`). One soundfont is played at a time, its first preset (the website sends a file holding one preset).

## Files

| File | Role |
|---|---|
| `webplayer.h`, `webplayer.cpp` | API `extern "C"` of the module (`pp_*`, see the header) |
| `polyphone_player_worklet.js` | processor `polyphone-player` of an AudioWorklet, which instantiates the module |
| `CMakeLists.txt` | build with Emscripten |
| `demo.html` | page to try the player with a file of the computer |

The build gives `polyphone_player.wasm` (about 320 kB, 152 kB with gzip -9) and `polyphone_player_worklet.js`. On the
website they go in `resources/web_player/` (branch `resources`), copied in `includes/` when a version is installed.

## Build

Emscripten is installed with emsdk outside the repositories (version used: **Emscripten 7.0.1**, emsdk "latest" of
2026-12-01, with node 24.19.0):

```bash
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk && ./emsdk install latest && ./emsdk activate latest
```

Then, from the root of the repository:

```bash
source ~/emsdk/emsdk_env.sh
emcmake cmake -S sources/web_player -B build/web_player
cmake --build build/web_player
```

The synth core is built with `SYNTH_CORE_SF2_ONLY` (no sfz, no dls, no libsndfile), libvorbisfile comes from the ports
of Emscripten (`-sUSE_OGG=1 -sUSE_VORBIS=1`). The module is built:

- with `-O3` and without threads: they would need `SharedArrayBuffer`, so the headers COOP and COEP, which would break
  other contents of a page (analytics, reCAPTCHA, videos);
- with `-sSTANDALONE_WASM --no-entry`: no JavaScript glue of Emscripten, which does not work in an
  `AudioWorkletGlobalScope`. The module only imports `clock_time_get`, `fd_write`, `proc_exit`, `fd_close` and `fd_seek`
  (WASI) and `emscripten_notify_memory_growth`, given by the worklet;
- with `-fwasm-exceptions` (native exceptions, no glue) and `-sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=4GB`.

## The worklet

The page creates `new AudioWorkletNode(context, 'polyphone-player', {numberOfInputs: 0, numberOfOutputs: 1,
outputChannelCount: [2]})` after `audioWorklet.addModule`, then talks with it through its port:

| Message of the page | Answer |
|---|---|
| `{type: 'init', wasm: ArrayBuffer}` (the bytes of the module, transferred) | `{type: 'ready'}`, or `{type: 'error', stage: 'init', message}` |
| `{type: 'load', id, data: ArrayBuffer}` (an sf2 or sf3 file, transferred) | `{type: 'progress', id, ratio}` from time to time, then `{type: 'loaded', id, ms}`, or `{type: 'error', stage: 'load', id, code, message}` (`code`: `'memory'` when the memory is missing, `'invalid'` otherwise) |
| `{type: 'noteOn', key, velocity}`, `{type: 'noteOff', key}`, `{type: 'allNotesOff'}`, `{type: 'gain', db}` | none |

- The worklet compiles the module from its bytes: a `WebAssembly.Module` is not given to a worklet by every browser.
  It gives the module only the functions it imports (an unknown one is refused with its name), the time from `Date`
  (`performance` is not in every worklet), and creates its views again when the memory grows. A file received before
  the module is ready is read once it is.
- A new file replaces the current one, whose voices stop quickly; the page sends `allNotesOff` before. The notes are
  heard from the next block.
- A file is read progressively, its samples a part per block of 128 frames (`pp_open`, then `pp_load_next`), so that the
  audio and the notes go on: a note asking for a sample not read yet is silent, and its sample is read first. Read at
  once, the largest preset of `FluidR3_GM` converted into sf3 took 170 to 310 ms (more than the 200 ms accepted), the
  whole `TimGM6mb.sf3` 410 to 460 ms. The budgets `LOAD_BYTES_PER_BLOCK` (2 MB of an sf2, 0.9 ms per MB) and
  `LOAD_COMPRESSED_BYTES_PER_BLOCK` (8 kB of Ogg Vorbis, 160 ms per MB) give about 1.5 ms of reading per block, one
  sample at least: a sample of an sf3 is decompressed at once, up to 10 to 20 ms for the largest ones (a block of audio
  is late then). Measured in node (`tests/web_player/measure_load.mjs`):

  | File | At once (`pp_load`) | Progressively |
  |---|---|---|
  | FluidR3_GM, preset 0:0, sf2 (7.8 MB) | 4 ms | 4 blocks, the longest 2 ms |
  | FluidR3_GM, preset 128:16, sf2 (11.5 MB, the largest) | 7 ms | 6 blocks, the longest 1 ms |
  | FluidR3_GM, preset 0:0, sf3 (1.4 MB) | 133 ms | 39 blocks, the longest 9 ms |
  | FluidR3_GM, preset 128:16, sf3 (1.9 MB, the largest) | 211 ms | 86 blocks, the longest 11 ms |
  | TimGM6mb.sf3, whole (3.3 MB) | 460 ms | 286 blocks, the longest 5 ms |

- The memory of the module is about 40 MB once the synth is prepared (the voices of the polyphony), plus the samples
  read (2 bytes per value, 3 for 24 bits).

## Demonstration

```bash
cd build/web_player && python3 -m http.server
```

Then open http://localhost:8000/demo.html, click "Start the audio" and choose an sf2 or sf3 file: its first preset is
played by the keyboard (mouse, touch, or the keys of the computer by position). A file of a whole soundfont is accepted,
only its first preset is heard.

## Tests

`tests/web_player` (see its README) plays the same cases with the API natively and with the worklet and the module in
node, and compares the renderings.
