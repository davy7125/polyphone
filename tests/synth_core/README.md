# Tests of the synth core without the editor

The synth core (`sources/synth_core`) plays soundfonts without Qt, for a plugin. These tests check
how its classes behave between the threads of a plugin, where the audio thread must never wait.

## stress_threads

An "interface" thread reads soundfonts with `SynthSoundfontFile` (from the file or from its content
in memory, at once or progressively: played at once, while two threads read their samples as the
plugin does) and replaces the soundfont played, while the audio thread plays notes
on the 16 channels (`MidiProcessor`, `SynthChannels`, `SynthCore`). The interface also sends notes
through a `SynthQueue`, as a virtual keyboard would. A soundfont replaced is removed by the audio
thread (`SynthSoundfontSet::remove`, its voices released quickly), marked as unused once it has no
voice anymore (`checkRemoved`) and deleted by the interface (`deleteUnused`).

Built with ThreadSanitizer, it shows the data races between both threads. Built with
AddressSanitizer, it shows the memory read after being freed, for instance the sample data of a
soundfont deleted while voices still read it.

```bash
cmake -S tests/synth_core -B build/synth_core_tsan -DSANITIZER=thread
cmake --build build/synth_core_tsan
build/synth_core_tsan/stress_threads 20 <soundfont> [<soundfont>...]

cmake -S tests/synth_core -B build/synth_core_asan -DSANITIZER=address
cmake --build build/synth_core_asan
build/synth_core_asan/stress_threads 20 <soundfont> [<soundfont>...]
```

At the end, each soundfont is read progressively again: a sample asked by a note must be read first,
and the data must be the one read at once.

The first argument is the duration in seconds. Give several soundfonts of different sizes, an sf3
file among them (for instance the soundfonts of `tests/render`: `polyphone-test.sf2`,
`VintageDreamsWaves-v2.sf3`, `FluidR3_GM.sf2`). The test prints what happened and `OK`, or `FAILED`
if a soundfont cannot be read, if the synth computes an invalid value or nothing, if no soundfont
could be deleted while playing, or if the progressive reading differs. The sanitizer reports are
printed before.

ThreadSanitizer may refuse to start on recent kernels ("unexpected memory mapping"): run it with
`setarch -R` (no address randomization).

## check_formats

Checks that `Sf2Reader` recognizes the SFe files (form type beginning with `SFe` whatever the case, or `RIFS` file) and refuses
an empty one, and still reads the soundfonts given as arguments.

```bash
build/synth_core_tests/check_formats [<soundfont>...]
```

## check_envelope

Checks that the decay of the volume envelope is a straight line in dB, as in the sf2 and DLS specifications: a slope of 96 dB during
the decay time whatever the sustain, until the sustain level. A note continuing another one (legato) goes from its level to the
sustain with the same slope.

```bash
build/synth_core_tests/check_envelope
```

## dump_soundfont

Writes in JSON what `Sf2Reader` reads in a soundfont (sf2, sf3 or SFe), and the decoded samples in another file (32-bit floats).
It is used by `tests/sfe/run_reader_tests.py`.

```bash
build/synth_core_tests/dump_soundfont <soundfont> [<sample data file>]
```

## render_midi

Plays a MIDI file (two ports of 16 channels at most) with a soundfont, without the editor, and writes a stereo 32-bit float wav file
at 48 kHz. It can replace the executable of Polyphone in `tests/sfe/run_tests.py`.

```bash
build/synth_core_tests/render_midi <MIDI file> <soundfont> <wav file> [effects]
```

## fuzz_soundfonts

Reads and plays soundfonts that have been truncated or modified at random: it must neither crash, nor make an error of memory,
nor compute invalid values. To be built with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S tests/synth_core -B build/synth_core_fuzz "-DSANITIZER=address,undefined"
cmake --build build/synth_core_fuzz
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=allocator_may_return_null=1 \
    build/synth_core_fuzz/fuzz_soundfonts 60 <seed> <soundfont> [<soundfont>...]
```

The first arguments are the duration in seconds and the seed: run several ones at the same time with different seeds. Small files
give more iterations (the ones of `tests/sfe/sfe4-tests.tar.xz` for instance). The file being tested is written in
`fuzz_<seed>.bin`, which is kept after a crash: give it with the duration 0 to reproduce the crash.
