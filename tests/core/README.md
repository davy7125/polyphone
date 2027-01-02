# Tests of the soundfonts of the editor

The classes of the editor without its interface (`sources/core`), to check what the command line cannot do.

## edit_soundfonts

Edits, converts, saves and copies soundfonts in the formats sf2, sf3 and SFe, with an undo after each change:

- SFe samples: the container is kept as long as the audio does not change, FLAC otherwise; the original container is back after an
  undo, even if the file has been saved in between; the samples that were not in memory are read in the new file;
- conversions from sf2 and sf3 to SFe and back: same audio, and same file as before once they are undone;
- sf3 file whose sample has been changed, saved without compressing it;
- presets copied in a new soundfont of each format. The files `copy_*` are written for `tests/sfe/run_writer_tests.py`, which checks
  that they sound like the files converted.

```bash
cmake -S tests/core -B build/core_tests && cmake --build build/core_tests --target edit_soundfonts --parallel 4
build/core_tests/edit_soundfonts <working directory> <sf2 file> <sf3 file> <SFe file>
```
