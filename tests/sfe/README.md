# SFe compliance tests

The 237 tests of [spessasynth_sfe](https://github.com/spessasus/spessasynth_sfe) (47 banks with their MIDI files), played by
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
  - SND-05 and SND-06: optional, there is no third effect,
  - MOD-26: variation of a noise at the limit of the measure (1.53 dB for 1.5 dB, and 1.48 dB in the reference);
- `to check by hand`: nothing can be heard (CON-20 and CON-34: names of the presets, see `files/TESTS.md` in the working directory);
- `FAILED`: the measures that are wrong are printed.

The MIDI behavior has a required part and a recommended one (section 11 of the specification). Required (21 tests): `MID` except the
ones below, `SEL-01` to `SEL-03`, `SEL-14`, `SEL-20` and `SEL-21`. Recommended (30 tests): `MID-03`, `MID-04`, `MID-11`, `MID-17` to
`MID-21`, `MID-25`, and the other `SEL`.

| Groups | Subject | Tests |
|---|---|---|
| 10 to 40 | Generators, modulators, `DMOD`, sends | 145 |
| 50 to 52 | MIDI behavior | 24 |
| 60 to 65 | Choice of the presets | 27 |
| 70 to 101 | Reading of the files | 41 |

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

## Sound

`run_synth_tests.py` checks the synth on what the compliance tests do not cover: pitch wheel and its sensitivity changed during a note,
offsets of the generators given by the non-registered parameters of the sf2 format (sf2 section 9.6, which applies to SFe), and linked
modulators: same result with a source used directly and through a linear modulator linked to another one, for each curve, then
value of the input, identical modulators and ignored modulators.

```bash
python3 tests/sfe/run_synth_tests.py <polyphone executable or build/synth_core_tests/render_midi> <working directory>
```

## Writing of the files

`run_writer_tests.py` checks the files written by Polyphone and the conversions:

- each bank of the compliance tests is saved twice: same content, same containers, same sound, second file identical to the first one;
- samples of any length, sample rate and resolution written in FLAC, and decoded by the reference decoder if `flac` is installed;
- sf2 to SFe (preserving and extended conversions), SFe to sf2 and sf3, with the list of what is lost, including the instruments and the
  presets that an unknown parameter makes silent;
- linked modulators converted to sf2, then back to SFe, in an instrument and in the default modulators: links with the right
  positions, chains without effect removed;
- wav files imported from an sfz file, parameters exported to sfz and dls files then imported;
- disk full and writing interrupted: the file replaced is intact (Linux or macOS);
- with `edit_soundfonts` (`tests/core`): editions, undo, and elements copied between soundfonts of different formats.

```bash
python3 tests/sfe/run_writer_tests.py <polyphone executable> build/synth_core_tests <working directory> [build/core_tests/edit_soundfonts]
```

A soundfont converted from sf2 to SFe does not sound exactly the same, the rules of both formats being different. Measured with the
cases of `tests/render`: the level differs by 0.1 dB at most on average (FluidR3, TimGM6mb, VintageDreams and the test soundfont).
The decay of the volume envelope is the same in both formats, a straight line in decibels.

## Files

`sfe4-tests.tar.xz` is a copy of the tests, because the files of the release `latest` of spessasynth_sfe change. Version: commit
`9992e07` (draft 4), release of 2027-01-02. It contains the banks, the MIDI files, `TESTS.md` (description of each test) and
`measure.mjs`. The latter is `measure.ts` bundled with the sources of spessasynth_sfe (CC0) and spessasynth_core 4.5.0
(Apache 2.0): the measures are the functions `verify` used by the author of the tests for the reference renderings. The FLAC encoder
writing the banks is not needed for the measures: `no_flac.ts` replaces it.

To change the version, run `make_archive.sh` with the new sources and the new release, then check the measures themselves on the
reference renderings (`*-reference.flac` of the release, `flac` being needed), which must all pass:

```bash
python3 tests/sfe/run_tests.py --references <content of sfe4-spec-test.zip> <working directory>
```
