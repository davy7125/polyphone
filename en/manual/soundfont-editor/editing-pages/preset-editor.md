When clicking on one or more preset(s) in the [tree](manual/soundfont-editor/tree.md), the editing page of presets appears.
A preset is a combination of one or more instruments and is the element visible from outside a [soundfont](manual/annexes/the-different-soundfont-formats.md#doc_sf2).

Similarly to the [instrument editor](manual/soundfont-editor/editing-pages/instrument-editor.md), several parts are present:

* the [table](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table),
* the [range editor](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range) when the button :guilabel:`Edit ranges` of the [toolbar](manual/soundfont-editor/toolbar.md#doc_view) is clicked,
* the [modulator section](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator).


![Preset page](images/edit_preset.png "Preset page")


If only one preset is selected, the page allows the editing of the global parameters of the preset and the parameters of all its divisions.
In the case where several presets are selected, the global parameters of each of these presets can be edited.


## Differences with the instruments {#doc_diff}


The parameters edited here are said to be relative, unlike the parameters of an instrument which, except in special cases, are said to be absolute.
The values of the parameters of a preset are added to or multiplied with the parameters of the instruments that compose it.
For this reason, an attenuation (or any other parameter) can be negative at the preset level, which is not the case at the instrument level.
Some parameters are not editable at the preset level:

* loop playback,
* root key,
* exclusive class,
* fixed key,
* fixed velocity,
* the four offsets.

A preset is identified by a preset number and a bank number, this combination being unique and adjustable below the table.
Each bank comprises 128 presets (numbered from 0 to 127).

The last bank (128) is usually used for percussion kits.


### Bank LSB {#doc_lsb}


The bank number is the one chosen by the MIDI controller 0, also called MSB.
The button :guilabel:`+ LSB`, next to the bank number, displays a second number between 0 and 127: the LSB of the bank, chosen by the MIDI controller 32.
It is used for example by the [XG standard](manual/annexes/midi-standards.md#doc_xg) to offer variations of an instrument.
As soon as a preset of the soundfont uses an LSB, it is displayed for all of them, and written in small characters after the bank number in the lists.

Many players cannot play a preset whose LSB is not 0: use it only if the soundfont is intended for a compatible player.
In Polyphone and its [plugin](manual/plugin.md), when the LSB requested by a MIDI message does not exist in the soundfont, the preset of the same bank without LSB is played.
