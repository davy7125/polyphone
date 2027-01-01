# SFe compliance tests

The 234 tests of [spessasynth_sfe](https://github.com/spessasus/spessasynth_sfe) (45 banks with their MIDI files), played by
Polyphone and measured. Each test has a criterion (level, pitch, duration): the renderings are not compared with the ones of
spessasynth_core, whose filter and interpolation are different.

## Usage

Python 3.12 and Node.js 20 or later are needed.

```bash
python3 tests/sfe/run_tests.py <polyphone executable> <working directory> [--groups 10-40,88] [--verbose]
```

The executable is the one of Polyphone, or `render_midi` (`tests/synth_core`): the synth core alone, as in the plugin.

The exit code is 0 if everything passes, 1 if a test fails, 2 if this version of Polyphone does not read the SFe files (no
test is run). The settings of the synth of the user are not used: the effects are off, except for the group 40.

Results of a test:

- `passed`: every measure is right, or the bank is refused as it must be (groups 74, 75, 81, 82, 83, 87 and 94);
- `known difference`: the only wrong measures are in `known_differences.json`:
  - CON-15: Polyphone follows the tickets of spessasynth_sfe instead of the draft 3,
  - SND-05 and SND-06: optional, there is no third effect,
  - MOD-26: variation of a noise at the limit of the measure (1.53 dB for 1.5 dB, and 1.48 dB in the reference);
- `to check by hand`: nothing can be heard (CON-20: names of the presets, see `files/TESTS.md` in the working directory);
- `FAILED`: the measures that are wrong are printed.

| Groups | Subject | Tests |
|---|---|---|
| 10 to 40 | Generators, modulators, `DMOD`, sends | 146 |
| 50 to 52 | MIDI behavior | 23 |
| 60 to 65 | Choice of the presets | 27 |
| 70 to 99 | Reading of the files | 38 |

The last 10 ms of each measure are ignored: a player may send the MIDI events at the beginning of an audio block, hence a little
earlier than their time, whereas the original measures expect an event to have no effect before.

## Reading of the files

`run_reader_tests.py` checks what the compliance tests do not cover, with files written by `sfe_writer.py`: FLAC containers (bit
for bit with the reference encoder, `flac` being needed), UTF-8 names cut between `pdta` and `xdta`, unknown generators and
their flag "required", attenuations, lengths, `RIFS` files of more than 4 GB (sparse files), names of more than 20 characters of
the sf2 files. `dump_soundfont` is in `tests/synth_core`:

```bash
cmake -S tests/synth_core -B build/synth_core_tests && cmake --build build/synth_core_tests
python3 tests/sfe/run_reader_tests.py build/synth_core_tests/dump_soundfont <working directory>
```

## Files

`sfe4-tests.tar.xz` is a copy of the tests, because the files of the release `latest` of spessasynth_sfe change. Version: commit
`3cbef41` (draft 3), release of 2026-11-20. It contains the banks, the MIDI files, `TESTS.md` (description of each test) and
`measure.mjs`. The latter is `measure.ts` bundled with the sources of spessasynth_sfe (CC0) and spessasynth_core 4.4.16
(Apache 2.0): the measures are the functions `verify` used by the author of the tests for the reference renderings.

To change the version, run `make_archive.sh` with the new sources and the new release, then check the measures themselves on the
reference renderings (`*-reference.flac` of the release, `flac` being needed), which must all pass:

```bash
python3 tests/sfe/run_tests.py --references <content of sfe4-spec-test.zip> <working directory>
```
