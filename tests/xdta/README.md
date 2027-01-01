# Tests of the xdta extension

An sf2 file references its divisions, parameters and modulators by 16-bit indexes. Beyond 65535, Polyphone writes the
upper 16 bits in an `xdta` list ([proposal](https://github.com/spessasus/soundfont-proposals/blob/main/extended_limits.md)).

```bash
python3 tests/xdta/run_tests.py <polyphone executable> <working directory>
```

Soundfonts are generated, converted to sf2 and sf3 by the command line of Polyphone, and the files written are read by the
script: their instruments and presets must be the ones generated. The `xdta` list and the warning must be there only if
a limit is exceeded.

| Case | Purpose |
|---|---|
| `small` | `xdta` list not necessary: read, not written |
| `unsound` | `xdta` list that does not match the `pdta` part: ignored |
| `copied` | Lower bits copied as upper bits in the terminal records of the divisions, as in `GeneralUser-xdta.sf2` |
| `large_instruments`, `large_presets` | More than 65535 divisions, parameters and modulators in the instruments or the presets |
