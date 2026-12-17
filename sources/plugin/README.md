# Polyphone plugin

Soundfont player (sf2, sf3, sfz and dls) for the hosts of audio plugins, made with the synth of the
editor (`sources/synth_core`): a soundfont sounds the same in a host and in Polyphone. Formats: VST3, CLAP,
LV2, AU (macOS) and a standalone application ("Polyphone Player", not distributed), made with [JUCE](https://juce.com) and
[clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions).

## Features

- A soundfont opened with the button, the recent files or a drop on the window: sf2, sf3, sfz (its
  samples being the files it references) or dls. The sfz and dls files are converted as the editor
  imports them, by the same code. The structure of the file is read at once (a few milliseconds):
  the instruments are shown and can be played. Its samples are read afterwards by other threads
  (several for an sf3 file, whose samples are decompressed), a spinner being shown in front of its
  name meanwhile (the share read in its tooltip). A note whose samples are not read yet is silent:
  the samples of the notes played and of the instruments chosen (from the middle of the keyboard,
  including the ones chosen by program changes) are read first, then the others in the order of the
  file. Offline, the rendering waits for all of them. Once everything is read, nothing is read while
  playing (the file is closed). The instances
  of the plugin playing the same file in a host (one per track for instance) share it: it is read and
  kept in memory once (it is read again if the file changed).
- Instruments played in three modes (the presets of the soundfont, called instruments in the
  interface, the term of the musicians):
  - **One instrument**: the same instrument on the 16 MIDI channels;
  - **16 channels**: each channel plays the instrument chosen for it, or the one chosen by its program
    changes (bank select then program change, bank 128 on the channel 10), as a General MIDI synth;
  - **MPE**: the same instrument played by an MPE controller (MIDI Polyphonic Expression), each note
    having its own channel, thus its own pitch bend, pressure and controllers. A lower zone of 15
    channels is used until the controller sends its configuration (RPN 6). The master channel of a
    zone sends the messages of all its notes: its pitch bend is added to the one of each note, its
    controllers apply to all of them (except the timbre, CC 74). The pitch bend range is 48
    semitones for the notes and 2 for the master channel, changed by the RPN 0.
- Notes at the frame: offline, or in real time with a fixed latency (Settings), a note starts at the
  frame of its MIDI message, whatever the size of the blocks given by the host. The rendering does
  not depend on the size of the blocks, except rounding errors (about -140 dBFS) and the parameters
  automated, applied at the start of a block. The other messages (release, controllers) change a
  note from the next chunk of 64 frames it computes from its start. In real time without a fixed
  latency (default), the messages of a block are moved together so that its first note starts at
  the beginning of the block (the first message if no note starts): the notes played live start
  half a block sooner on average, as with the players ignoring the positions in the blocks, and
  the durations between the messages of a block are kept (a short note is not lost).
- Multiple outputs (Settings, disabled by default): the outputs "Channel 1" to "Channel 16" receive
  the part of the notes of their channel without effect, and the output "Effects" the part sent to
  the reverb and the chorus, after them. A channel goes to the main output if its output is not
  enabled by the host. Without this setting, all is mixed in the main output and the other outputs
  are silent: some formats (LV2) or hosts always enable all outputs. The setting is disabled in the
  standalone application, which only plays the main output (the player of JUCE).
- Parameters that the host can automate, with the ranges of the settings of the editor except the
  gain (+/-24 dB instead of +/-50 dB): gain,
  reverb (level, size, width, damping), chorus (level, depth, frequency), transposition (except the
  percussions), reference pitch (frequency of A4), temperament or scale and its tonality (the ones of
  the editor, in categories, then a custom temperament; the notes outside a scale are not played),
  switches of the temperament, of the reverb and of the chorus, velocity: default modulator
  to the filter cutoff (automatic by default: the one of each soundfont, found by
  `Sf2Reader::getVelToFilterType`; SoundFont 2.01, SoundFont 2.04 or disabled imposed otherwise, as in
  the editor; its behavior explained by an information icon) and curve applied to the velocity of
  the notes (power 3^(-curve / 100), linear by default), both drawn in a graph. A soundfont with its
  own default modulators (DMOD chunk of an sf2 or sf3 file) uses them instead of the ones of the
  sf2 format: the setting of the default modulator has no effect on it. Play mode: poly (default),
  mono or legato with the priority of the latest, the highest or the lowest key held, and the glide of
  the legato (Off, then up to 5 s). The drums (bank 128) and the MPE mode stay polyphonic. Envelope
  (switch, mode, then the values of each mode): relative (attack, decay and release multiplied from
  x0.1 to x10, logarithmic, also for the modulation envelope; sustain level raised or lowered by up
  to 20 dB) or fixed (attack from 1 ms to 10 s, decay and release from 1 ms to 20 s, sustain from -96
  to 0 dB, the volume envelope only), the soundfont being kept with x1 and 0 dB or at the beginning of
  the ranges of the fixed mode ("Soundfont"); the drums are not changed.
- Interface: the gain in the header (its value shown, its arc colored from 0 toward the left or the
  right), the presets on the left (the room left by the groups); on the right the note (play mode,
  with the glide on its right for the legato; reference pitch: note from A#3 to A4
  = its frequency, the note keeping its pitch whatever the temperament; transposition) beside the
  velocity, then the temperaments and scales, the envelope (mode on the left side of the switch, the
  knobs of the mode, a graph of the envelope with the durations compressed: an example of envelope of
  a soundfont and the one played in relative mode, the stages keeping the soundfont dashed in fixed
  mode), the reverb and the chorus (the knobs having the same width). These four groups have a switch,
  also a parameter: off, the group is
  collapsed and its temperament, envelope or effect is not applied (equal temperament with all the
  notes, envelopes of the soundfont, effect level 0), its settings being kept; the switches missing in
  a state saved before them are on for the effects heard and a temperament other than the equal one.
  The collapsed groups are gathered to save room (`PluginEditor::getGroupRows`): if only one effect is
  expanded, all the collapsed groups are in a column beside it (the reverb staying on the left, the
  chorus on the right), below the temperaments and the envelope if they are expanded; otherwise the
  effects are side by side, as the temperaments and the envelope if both are collapsed, and three
  collapsed groups share one row.
  The temperaments and scales: temperament, tonality,
  notes not used played anyway (disabled by default) and the fine tunes of the 12 notes, editable (the
  custom temperament). The height of the window follows the groups expanded. The note of the
  reference pitch and the custom temperament are saved in the state, not as parameters. The lists on
  the right (play mode, temperament, tonality, note of the reference pitch, transposition, default modulator)
  change with the mouse wheel, one item per notch (the notes of the reference pitch and the transpositions
  listed from the highest, the wheel going up raising them); not the lists of the 16 channels, the wheel
  scrolling them. The wheel over the frequency of the reference pitch changes it by 0.1 Hz (for A4). The
  velocity curve is filled from its middle (linear) to the value chosen, its current value being in
  bold in the tooltip of the slider and of its graph.
- A keyboard showing the notes received and played with the mouse, the number of voices, the share of
  the processor taken, the version of Polyphone (`sources/version.txt`, with its identifier) and a
  panic button (all sounds stopped, controllers reset).
- Settings: polyphony, channel of the keyboard, language, fixed latency (see above), clipping of the
  outputs to [-1; 1] (enabled by default; disabled, the host receives the higher values and mixes
  them as floating-point numbers), and the soundfont stored in the project of the host (the project
  can then be opened without the file; not possible with an sfz file, whose samples are other files).
- Interface in the languages of the editor: the language of the system by default, or the one chosen
  in Settings > Language (shared by all instances, saved with the recent files). The open windows
  change at once; the names of the parameters and of the outputs given to the host are the ones of
  the language when the plugin is loaded (always English in LV2, whose description is written during
  the build). The standalone application is translated too (audio and MIDI settings, file chooser of
  JUCE).
- Offline rendering of the host: the computation time never limits the voices.

The state saved by the host contains the parameters, the instruments played, the polyphony and the path of the
soundfont (and its content if it is stored). When a project is opened, the structure of the soundfont
is read when the state is restored, so that an offline rendering can start at once (waiting for the
samples not read yet): the host does not wait for the samples.

The controllers received from the host are always absolute values (the editor detects the relative
values of some MIDI devices).

In VST3, JUCE declares a parameter for each MIDI controller of each channel (a VST3 plugin does not
receive them otherwise), 0 being its default value. Some hosts (SoundCraft) send the values of all
parameters when the playback starts: a channel receiving all its controllers in the same block is
thus considered as initialized, its values 0 being replaced by the initial ones (volume, expression,
balance, pan, pitch bend). Otherwise the plugin would be silent.

## Build

```bash
cmake -S sources/plugin -B build/plugin
cmake --build build/plugin
```

The plugins are in `build/plugin/PolyphonePlugin_artefacts/Release`: `VST3/Polyphone.vst3`,
`CLAP/Polyphone.clap`, `LV2/Polyphone.lv2`, `Standalone/polyphone-player` (`Polyphone Player` on macOS and
Windows, another name than the editor) (and `AU/Polyphone.component` on
macOS). Copy them in the folders of the hosts, for instance `~/.vst3`, `~/.clap` and `~/.lv2` on Linux.

Requirements:
- CMake 3.22 or more, a C++17 compiler;
- libvorbisfile (sf3 files), found by CMake or pkg-config, or downloaded and built with
  `-DPOLYPHONE_FETCH_VORBIS=ON` (Windows, macOS);
- libsndfile (samples of the sfz files, waves of the dls files), found by CMake or pkg-config, or
  downloaded and built with `-DPOLYPHONE_FETCH_SNDFILE=ON` (Windows, macOS): built this way, it has no
  external library and cannot read the samples in flac, ogg or opus (wav and aiff can be read);
- on Windows and macOS, both libraries can also come from [vcpkg](https://vcpkg.io), static and complete
  (flac, ogg, opus and mp3 read), as the official builds do (`.github/workflows/build-plugin.yml`):
  `vcpkg install --triplet <triplet> --overlay-triplets=packaging/vcpkg-triplets libsndfile libvorbis`,
  then `-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=<triplet>
  -DVCPKG_OVERLAY_TRIPLETS=packaging/vcpkg-triplets -DVCPKG_MANIFEST_MODE=OFF`, the triplets being
  `x64-windows-polyphone` (with `-T ClangCL`), `arm64-osx-polyphone` and `x64-osx-polyphone`;
- on Windows, the runtime of Visual C++ is linked in the plugin (`/MT`, no Visual C++ Redistributable needed):
  libraries given by another way than these must be built with it too, or the link fails;
- on Linux, the packages needed by JUCE: ALSA, freetype, fontconfig and the X11 libraries
  (Fedora: `alsa-lib-devel freetype-devel fontconfig-devel libX11-devel libXcomposite-devel
  libXcursor-devel libXext-devel libXinerama-devel libXi-devel libXrandr-devel libXrender-devel
  mesa-libGL-devel`; Debian / Ubuntu: `libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev
  libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxi-dev libxrandr-dev libxrender-dev
  libgl-dev`).

JUCE and clap-juce-extensions are downloaded at the configuration (versions fixed in
`CMakeLists.txt`), unless local copies are given with `-DPOLYPHONE_JUCE_DIR=<path>` and
`-DPOLYPHONE_CLAP_JUCE_EXTENSIONS_DIR=<path>`.

The version is the one of the editor, read in `sources/version.txt` (its numbers only: `2.7.0` for
`2.7.0-BETA`).

## Sources

- `pluginengine`: the synth of the plugin without JUCE. The soundfont, read by `SynthSoundfontFile`,
  is played on the 16 channels by `SynthCore`, `MidiProcessor` and `SynthChannels`. The requests of
  the other threads (soundfont, presets, panic) go through a `SynthQueue` and are applied by the audio
  thread, which never waits: a soundfont replaced is released once no voice reads it anymore
  (`SynthSoundfontSet`), and a sample not read yet is not played (`ISynthSample::loadData`). The MIDI messages are processed at their position in the blocks (possibly
  moved together, see above), the sound being computed at the frame (`SynthCore::renderExact`). The
  velocity curve is applied to the notes before the synth. In the mono and legato modes,
  `SynthChannels` keeps the keys held on each channel and plays the one having the priority: a mono
  note starts with its attack (the notes of the channel stopping quickly), a legato note continues the
  previous one (`SynthCore::playPresetLegato`): the voices whose zones also play the new key change
  their pitch (with the glide), the other zones start from their loop without attack, crossfading
  with the previous voices. The envelope is given to the synth in its configuration
  (`SynthCoreConfig::envelopeChanges`): `VoiceParam` adds it to the zones of the presets except the
  drums, with the modulators, so that the voices playing follow it.
- `pluginsoundfont`: the soundfonts read, shared by the instances of the plugin in the process, and
  the threads reading their samples (without JUCE).

The files are read by `SynthSoundfontFile` (`sources/synth_core`) with the readers of the editor:
`Sf2Reader` for sf2 and sf3, `SfzReader` and `DlsReader` for sfz and dls. These two convert a file
into a soundfont through `ISoundfontBuilder`, written by the editor into its model and by the plugin
into its own (`SampleFileReader` reading the samples with libsndfile).
- `pluginprocessor`: the `juce::AudioProcessor` (parameters, state, structure of the soundfont read in
  another thread when it is opened by the interface, in the calling thread when a state is restored).
- `plugineditor`: the interface, with the colors of the theme "Dark, orange" of the editor.
- `plugintemperamentkeyboard`: the fine tunes of the 12 notes (as `TemperamentKeyboard` in the editor).
- `plugintranslator`: the translations, without Qt (see below).

## Translations

The texts of the plugin are in the translation files of the editor
(`sources/resources/translations/polyphone_XX.ts`), in the contexts `PluginEditor`, `PluginProcessor`
and `PluginJuce`: they are updated with the ones of the editor (`update_translations` target of
`sources/CMakeLists.txt`) and translated with Qt Linguist. In the
sources, a class declares `Q_DECLARE_TR_FUNCTIONS(Class)` and calls `tr("text")`, as with Qt (the
macros are defined in `plugintranslator.h`).

`translations.cmake` extracts these contexts at the configuration, without Qt, and embeds them in the
plugin (a .ts file changed configures the project again). The context `PluginJuce` holds the texts of
JUCE shown by the plugin (`TRANS`), listed in `plugintranslator.cpp`: the list is to be checked when
JUCE is updated. A new language needs its name in `plugintranslator.cpp` (its code is shown
otherwise).

## Identifiers

The hosts know the plugin by its codes (`PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE`), its bundle
identifier, its LV2 URI and its CLAP identifier, all in `CMakeLists.txt`. They must not change once a
version is published, otherwise the projects using the plugin could not find it anymore.

## Licenses

Polyphone is under the GPL v3. JUCE is used under the AGPL v3, clap-juce-extensions under the MIT
license; the VST3 SDK (MIT license since version 3.8) and the LV2 headers (ISC license) come with
JUCE.

## Tests

See `tests/plugin/README.md`: the plugins built (VST3, LV2 and CLAP) are loaded as a host does, the
rendering cases of `tests/render` played through them must be the ones of the editor, bit for bit.
