/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2026 Davy Triponney                                **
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

#ifndef MIDIPROCESSOR_H
#define MIDIPROCESSOR_H

#include <cstddef>
#include "attributetypes.h"
#include "imidivalues.h"
#include "imidilistener.h"

// State of the MIDI channels and processing of the MIDI events before they reach a listener:
// sustain and sostenuto pedals, (N)RPN, bank, relative controllers. The values are read by the modulators.
// The channel -1 is the one of the editor: an event of another channel that is not consumed is repeated on it.
class MidiProcessor: public IMidiValues
{
public:
    MidiProcessor();

    // Receiver of the processed events (possibly null)
    void setListener(IMidiListener * listener) { _listener = listener; }

    // Raw MIDI message: status byte and its data. The controllers of a device (external) can send relative values,
    // detected and converted; the ones of a host or of a file are always absolute.
    void processMidiMessage(const unsigned char * message, size_t length, bool external = true);

    // Velocity of a note-off when none is given (MIDI convention), also for a note-on with a velocity of 0
    static const int DEFAULT_NOTE_OFF_VELOCITY = 64;

    // MIDI events, external being true for the controllers of a device (whose relative values are detected)
    void processKeyOn(int channel, int key, int vel);
    void processKeyOff(int channel, int key, int vel);
    void processPolyPressureChanged(int channel, int key, int pressure);
    void processMonoPressureChanged(int channel, int value);
    void processControllerChanged(bool external, int channel, int numController, int value);
    void processBendChanged(int channel, float value);
    void processRPNChanged(int channel, int parameter, int value, bool isRegistered, int trigger);
    void processProgramChanged(int channel, uint8_t preset);

    // Release all keys of the channel -1, including the ones held by the pedals
    void stopAll();

    // Initial state of all channels, without notifying the listener: controllers back to their default values, no key
    // and no pedal held
    void resetChannels();

    // True if a channel plays an SFe soundfont (IMidiListener): its events are processed with the rules of the specification of
    // SFe 4.0 section 11 (banks, RPN and NRPN, controllers 120 to 127, system exclusive messages)
    bool usesSfeRules(int channel) const;

    // Group of 16 channels of this processor, for the system exclusive messages having a channel from 0 to 31 (or 63)
    void setChannelGroup(int group) { _channelGroup = group; }

    // System exclusive message, from 0xF0 to 0xF7: only for the channels playing an SFe soundfont
    void processSystemExclusive(const unsigned char * message, size_t length);

    // Value of a controller as long as it has not been received
    static int getDefaultControllerValue(int channel, int controllerNumber);

    // Bend sensitivity in semitones (and hundredths)
    void setBendSensitivityValue(int channel, float value);

    // MPE (MIDI Polyphonic Expression), disabled by default: each note is played on its own channel (member channel of a
    // zone) with its own pitch bend, pressure and controllers. The master channel of a zone (first channel for the lower
    // zone, last one for the upper zone) sends the messages for all its notes: its pitch bend is added to the one of each
    // member channel, its controllers are repeated on them (except the timbre, CC 74). Once enabled: a lower zone of 15
    // member channels, changed by the MPE configuration messages (RPN 6). The pitch bend range is 48 semitones on the
    // member channels and 2 on the master ones, changed by the RPN 0 (a member channel changing all of them).
    // The channels go back to their initial state when it is enabled or disabled, without notifying the listener.
    void setMpeEnabled(bool isEnabled);
    bool isMpeEnabled() { return _isMpeEnabled; }

    // IMidiValues implementation
    int getControllerValue(int channel, int controllerNumber) override;
    float getBendValue(int channel) override;
    float getBendSensitivityValue(int channel) override;
    int getModulationDepthRange(int channel) override;
    int getGeneratorOffset(int channel, int generator) override;
    MidiMode getMidiMode() override { return _midiMode; }
    int getMonoPressure(int channel) override;
    int getPolyPressure(int channel, int key) override;
    int getNoteOffVelocity(int channel, int key) override;

private:
    // Key released, by a note-off of velocity vel or otherwise (-1: pedal released, all notes off...), if no pedal holds
    // it: the listener is notified
    void releaseKey(int channel, int key, int vel);

    // Several keys released at once (IMidiListener)
    void beginKeyBatch(int channel);
    void endKeyBatch(int channel);

    // MPE zone: lower (master channel 0) or upper (master channel 15), ranges in hundredths of semitone
    struct MpeZone
    {
        int memberCount;
        int masterRange;
        int memberRange;
    };

    int getMpeZone(int channel, bool &isMaster);
    void resetMpeZone(int zone);
    void updateMpeChannel(int channel, bool notify); // Bend and sensitivity of a channel
    void updateMpeZone(int zone, bool notify);

    struct MIDI_State
    {
        // Configuration of a channel, the values being written and read by different threads
        volatile int _controllerValues[128];
        volatile bool _controllerValueIsRelative[128];
        volatile uint8_t _controllerValueIsRelativeCounter[128];
        volatile float _bendValue;
        volatile float _bendSensitivityValue;
        volatile int _modulationDepthRange; // RPN 5
        volatile int _generatorOffsets[champ_variationEffectsSend + 1]; // NRPN of the sf2 format
        volatile int _monoPressureValue;
        volatile int _polyPressureValues[128];
        volatile int _noteOffVelocities[128];

        // RPN memory
        unsigned char _rpnMSBparameter;
        unsigned char _rpnLSBparameter;
        unsigned char _rpnMSBvalue;
        unsigned char _rpnLSBvalue;
        bool _rpnIsRegistered;
    };

    struct Sustain_State
    {
        bool _currentKeys[128];
        bool _sustainedKeys[128];
        bool _sostenutoMemoryKeys[128];
        bool _isSustainOn;
        bool _isSostenutoOn;
    };

    // Channels playing an SFe soundfont (midiprocessorsfe.cpp)
    struct SfeState
    {
        uint8_t bankMsb, bankLsb, program;
        bool isDrum; // Flag of the drums
        uint8_t parameterMsb, parameterLsb; // RPN or NRPN selected
        bool isRegistered;
        uint8_t dataMsb, dataLsb;
        int generator;            // Selected by the NRPN of the sf2 format (sf2 section 9.6), possibly with several messages
        bool isGeneratorComplete;
    };
    void resetSfeState(int channel);
    void resetSfeChannels(MidiMode mode);
    bool processSfeController(int channel, int num, int value); // False if the controller is only a source of the modulators
    void processSfeData(int channel, bool isMsb);
    void setBank(int channel, bool isMsb, int value);
    void resetSfeParameter(int channel);
    void selectSfeGenerator(int channel, int value);
    void setBendSensitivity(int channel, int semitones, int cents);
    void setModulationDepthRange(int channel, int value);
    void setPartMode(int channel, int value);
    void selectSfePreset(int channel);
    void processPartParameter(int channel, int controller, int value);
    SfeState _sfeStates[16];
    MidiMode _midiMode;
    int _channelGroup;

    IMidiListener * _listener;

    // Last values, first is channel -1 (for the editor) then channel 1 to 16
    MIDI_State _midiStates[17];

    // Sustain / Sostenuto pedals
    Sustain_State _sustainStates[17];

    // MPE
    bool _isMpeEnabled;
    MpeZone _mpeZones[2];
    float _mpeBends[16]; // Pitch bend received on each channel
};

#endif // MIDIPROCESSOR_H
