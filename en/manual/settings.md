The software preferences are accessible either from the [home screen](manual/index.md) or from the [menu](manual/menu.md#doc_shortcuts) (shortcut :kbd:`Ctrl`+:kbd:`,`).
They are divided into six sections:

* [General](#doc_general)
* [Interface](#doc_interface)
* [Sound](#doc_sound)
* [Keyboard](#doc_keyboard)
* [AI assistant](#doc_ai_assistant)
* [Online repository](#doc_repository)

All modifications are saved immediately.


## General {#doc_general}


The :guilabel:`General` section allows the modification of the following parameters:

Audio backend
: Specifies the audio system and the device used to play sounds.
  The available systems depend on the operating system (for example WASAPI and ASIO on Windows, ALSA and JACK on Linux, Core Audio on macOS).
  Choosing “-” turns off the audio output.

Audio input
: Specifies the device recorded by the [recorder](manual/soundfont-editor/toolbar.md#doc_recorder) in the mode :guilabel:`Microphone → wav`, which is only open while the recorder is displayed in this mode.
  ASIO cannot be used for the input.

Buffer size
: Specifies the size of the audio buffer.
  A small buffer results in a small latency, but the sound may become scratchy.
  With the value :guilabel:`Default`, the size depends on the audio system.

Polyphony
: Maximum number of voices played at the same time, from 64 to 4096 (1024 by default).
  A voice is a sample being played: a note can use several voices, two with a stereo sample for instance.
  Beyond this number, notes fade out: first the released ones, then the quietest ones.
  The notes that have just started, as well as the highest and the lowest keys held, are kept as long as possible.

Processor load
: Maximum share of the processor time used for computing the voices, from 20 to 100% (60% by default).
  Beyond this share, notes fade out in the same way.
  A high value allows more notes to be played at the same time, but the sound may become scratchy.

MIDI input
: Specifies the MIDI input controlling the synthesizer and the virtual keyboard.

Moreover, it is possible to tick the following options:

Stereo editing: change linked sample
: When editing one side of a stereo sample, the other side is automatically edited the same.
  The same applies when editing a stereo instrument division: the division corresponding to the other channel (with the same note and velocity ranges) is edited the same.

Sample import: remove blank at start
: When importing a sample, any blank area located before the beginning of the attack is automatically removed (same effect as the tool “[Trim](manual/soundfont-editor/tools/sample-tools.md#doc_trim)” with an automatic detection of the background noise).

Sample import: remove blank at end
: When importing a sample, any blank area located at the end of the sound is automatically removed and replaced by a short fade-out (same effect as the tool “[Trim](manual/soundfont-editor/tools/sample-tools.md#doc_trim)” with an automatic detection of the background noise).


![Settings, general](images/settings_general.png "Settings, general")


## Interface {#doc_interface}


This section shows options related to the interface of the software:

Language
: The language may be changed here.

Key names
: Keys may be named depending on their number (according to the MIDI specification), or depending on the name of middle C (C3, C4 or C5).
  Key names may comprise sharps or flats.

Unique instance
: Open all files in a single window.

Restore tabs
: Reopen at startup the soundfonts and directories that were open when Polyphone was closed, in the same order, while the [home screen](manual/index.md#doc_home) remains displayed. Those that have been deleted, renamed or moved in the meantime are skipped.

Notifications
: Display on the [home screen](manual/index.md#doc_home) the [notifications](manual/index.md#doc_notifications) published on the website (alert, new version, announcement, appeal for support). When this option is disabled, nothing is downloaded.

Startup view
: Select the view to display when a soundfont is opened among the following: :guilabel:`General` (default), :guilabel:`Samples`, :guilabel:`Samples - first sample`, :guilabel:`Instruments`, :guilabel:`Instruments - first instrument - Table`, :guilabel:`Instruments - first instrument - Ranges`, :guilabel:`Instruments - first instrument - Envelopes, LFOs, filter`, :guilabel:`Instruments - first instrument - Timbre`, :guilabel:`Presets`, :guilabel:`Presets - first preset - Table`, :guilabel:`Presets - first preset - Ranges`. For the first instrument or preset, the last part sets the page displayed: [table](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), [range editor](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), [envelopes, LFOs and filter](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) or [timbre view](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre).

Sort divisions
: The order of the divisions within an instrument or a preset can be changed here: :guilabel:`by key range`, :guilabel:`by velocity range`, :guilabel:`in alphabetical order` or :guilabel:`none` (the order of creation).

Style
: The style of the interface elements.
  The style :guilabel:`Fusion` is the default one, and others may be proposed depending on the operating system (Adwaita, Windows, macOS…).

Colors
: Different predefined color sets are available for customizing the appearance of Polyphone.
  A manual selection of the colors of the text, the window, the buttons, the selection and the lists is also possible.
  Colors can be changed only with the styles :guilabel:`Fusion` and :guilabel:`Windows`.

Window borders
: Display or hide the window borders, for saving space on the screen (not available on macOS).
  Without borders, the windows of the virtual keyboard, the recorder and the MIDI player are moved by dragging their banner, which displays their title and a close button, and are resized by dragging their edges.

Decorations
: Background decorations in some lists can be deactivated for readability.

A modification of the language, the key names, the style, the colors, the window borders or the decorations is applied during the next start of the software.


![Settings, interface](images/settings_interface.png "Settings, interface")


## Sound {#doc_sound}


The :guilabel:`Sound` section makes it possible to modify the reverb (level, room size, damping and width) and the chorus (level, depth and frequency) of the synthesizer, along with its general volume.
The general volume may be changed with the volume MIDI controller if an external keyboard is connected.
A led on the left of :guilabel:`Reverb` and :guilabel:`Chorus` switches each effect on or off without losing its settings.
These settings can also be changed in the window of the [virtual keyboard](manual/soundfont-editor/toolbar.md#doc_keyboard_effects) while playing: a change is progressive and doesn't interrupt the notes being played.

Since the default modulator modifying the filter cutoff frequency has been changed between versions 2.01 and 2.04 of the sf2 specifications, it is possible to define here which behavior to use:

* :guilabel:`auto` (default): the behavior each soundfont has been made for is found when the soundfont is opened. This is based on the modulators that replace this default modulator in the instruments and presets, not on the version written in the file. SoundFont 2.04 is used if nothing allows to decide. The modulator is not set for a file in version 2.00, which doesn't have it;
* :guilabel:`SoundFont 2.01`: use the rule “lower the filter frequency taking into account the velocity IF the velocity is less than 64” (a clear and problematic gap can be heard between velocities 63 and 64);
* :guilabel:`SoundFont 2.04`: use the rule “lower the filter frequency taking into account the velocity” (no more gap);
* :guilabel:`disabled`: this default modulator is not set.

This setting has no effect on a soundfont having its own [default modulators](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).


![Settings, sound](images/settings_sound.png "Settings, sound")


## Keyboard {#doc_keyboard}


The keys of the computer keyboard used to control the [virtual keyboard](manual/soundfont-editor/toolbar.md#doc_keyboard) are defined in the :guilabel:`Keyboard` section.
The pitch may be increased or decreased octave by octave with the setting :guilabel:`First C`.

The tuning of the synthesizer is changed in the part :guilabel:`Tuning`, also displayed in the [virtual keyboard](manual/soundfont-editor/toolbar.md#doc_keyboard_tuning):

:guilabel:`Reference pitch`
: A note from A#3 to A4 and its frequency: this note sounds at this frequency whatever the temperament.
  The frequency is between 390 and 470 Hz for A4 (440 Hz by default), and in the same proportions for the other notes.

:guilabel:`Transposition`
: Transposition in semitones (from -12 to +12) of the notes played with the virtual keyboard, the computer keyboard or a MIDI input.

:guilabel:`Temperament`
: Equal temperament (default), one of the 226 temperaments and scales sorted in categories (historical temperaments, Western scales, scales of other musical traditions, equal divisions of the octave…), or the custom temperament.
  :guilabel:`Tonality` transposes the temperament or the scale so that its tonic is the chosen note.

The keyboard below shows the fine tune of each note in cents compared to the equal temperament, a dot marking the tonality:

* a value is changed with the mouse wheel or a vertical drag (finer with :kbd:`Ctrl`) and set back to 0 by a double click, the temperament shown then becoming the custom temperament;
* the context menu of a note changes its use (:guilabel:`Note used`) and moves the tonality to it (:guilabel:`Tonality on this note`);
* the notes not used by a scale are grayed: they are not played, unless :guilabel:`Also play the unused notes` is checked;
* the value of the note of the reference pitch is orange when it is not 0: this note keeps the frequency of the reference pitch, all the notes being shifted to compensate its fine tune.

The buttons on the right restore the default values of the reference pitch and the transposition, and of the temperament.
The reference pitch and the temperament can also be changed with MIDI RPN messages (master fine tuning, tuning program select and tuning bank select).


![Settings, keyboard](images/settings_keyboard.png "Settings, keyboard")


## AI assistant {#doc_ai_assistant}


In the :guilabel:`AI assistant` section, an AI assistant supporting the Model Context Protocol (MCP), such as Claude, can be allowed to browse, edit and analyze the soundfonts open in Polyphone.
Its changes are visible immediately in the editor and can be undone like any other change.

Allow AI assistants to access the open soundfonts
: Starts the MCP server of Polyphone (disabled by default).
  The line below shows the state of the server and its address, for instance “Server started, address: http://127.0.0.1:8642/mcp”.
  The server only accepts connections from this computer.

Port
: Port of the server, 8642 by default.
  Another port can be chosen if this one is already used by another program.

Command adding Polyphone to Claude Code
: Command to run in a terminal so that Claude Code can use Polyphone.
  The button :guilabel:`Copy` copies it to the clipboard.

Functions available for the AI
: List of the functions that the assistant can call, grouped in four categories: :guilabel:`Browsing`, :guilabel:`Editing`, :guilabel:`Tools` and :guilabel:`Sound analysis`.
  Their descriptions are the ones read by the assistant, in English.

The tutorial “[Edit soundfonts with Claude](tutorials/edit-soundfonts-with-claude.md)” explains how to connect Claude to Polyphone and gives examples of requests.


![Settings, AI assistant](images/settings_ai_assistant.png "Settings, AI assistant")


## Online repository {#doc_repository}


The email address and the password of an account can be entered here to link Polyphone with this account, a [Premium account](premium) unlocking the whole [online repository](manual/online-repository.md).
After a successful connection, Polyphone is automatically connected to the account at each start, until the button :guilabel:`Log out` is used.

The directory used when downloading soundfonts from the [online repository](manual/online-repository.md) can also be changed here.


![Settings, repository](images/settings_repository.png "Settings, repository")



*[JACK]: JACK Audio Connection Kit
*[ASIO]: Audio Stream Input/Output
*[MIDI]: Musical Instrument Digital Interface