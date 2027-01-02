/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2024 Davy Triponney                                **
**                                                                        **
**  This program is free software: you can redistribute it and/or modify  **
**  it under the terms of the GNU General Public License as published by  **
**  the Free Software Foundation, either version 3 of the License, or     **
**  (at your option) any later version.                                   **
**                                                                        **
**  This program is distributed in the hope that it will be useful,       **
**  but WITHOUT ANY WARRANTY; without even the implied warranty of        **
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the          **
**  GNU General Public License for more details.                          **
**                                                                        **
**  You should have received a copy of the GNU General Public License     **
**  along with this program. If not, see http://www.gnu.org/licenses/.    **
**                                                                        **
****************************************************************************
**           Author: Davy Triponney                                       **
**  Website/Contact: https://www.polyphone.io                             **
**             Date: 01.01.2013                                           **
***************************************************************************/

#ifndef IMIDIVALUES_H
#define IMIDIVALUES_H

class IMidiListener;

// Mode of a MIDI synthesizer, set by system exclusive messages: for the choice of the presets of the SFe soundfonts
enum MidiMode
{
    MIDI_MODE_GM,
    MIDI_MODE_GS, // Default
    MIDI_MODE_GM2,
    MIDI_MODE_XG
};

class IMidiValues
{
public:
    virtual ~IMidiValues() {}
    virtual int getControllerValue(int channel, int controllerNumber) = 0;
    virtual float getBendValue(int channel) = 0;
    virtual float getBendSensitivityValue(int channel) = 0;
    virtual int getModulationDepthRange(int channel) = 0; // RPN 5 (SFe): semitones * 128, 64 by default (50 cents)
    virtual int getGeneratorOffset(int channel, int generator) = 0; // NRPN of the sf2 format (SFe): in the unit of the generator
    virtual MidiMode getMidiMode() = 0;
    virtual int getMonoPressure(int channel) = 0;
    virtual int getPolyPressure(int channel, int key) = 0;

    // Velocity of the last note-off of a key (0 to 127), received even if a pedal still holds the key, or -1 if the key
    // has not been released by a note-off since it has been pressed
    virtual int getNoteOffVelocity(int channel, int key) = 0;
};

class DummyMidiDevice: public IMidiValues
{
public:
    int getControllerValue(int, int) override { return 0; }
    float getBendValue(int) override { return 0.f; }
    float getBendSensitivityValue(int) override { return 0.f; }
    int getModulationDepthRange(int) override { return 64; }
    int getGeneratorOffset(int, int) override { return 0; }
    MidiMode getMidiMode() override { return MIDI_MODE_GS; }
    int getMonoPressure(int) override { return 0; }
    int getPolyPressure(int, int) override { return 0; }
    int getNoteOffVelocity(int, int) override { return -1; }
};

#endif // IMIDIVALUES_H
