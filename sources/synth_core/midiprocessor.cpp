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

#include "midiprocessor.h"
#include <cstring>

// MPE: initial ranges of the pitch bend (hundredths of semitone)
static const int MPE_MASTER_RANGE = 200;
static const int MPE_MEMBER_RANGE = 4800;

MidiProcessor::MidiProcessor() :
    _midiMode(MIDI_MODE_GS),
    _channelGroup(0),
    _listener(nullptr),
    _isMpeEnabled(false)
{
    memset((MIDI_State *)_midiStates, 0, 17 * sizeof(MIDI_State));
    resetMpeZone(0);
    resetMpeZone(1);
    for (float &bend : _mpeBends)
        bend = 0.0f;

    resetChannels();
}

void MidiProcessor::resetChannels()
{
    memset((Sustain_State *)_sustainStates, 0, 17 * sizeof(Sustain_State));
    for (int channel = 0; channel <= 16; channel++)
    {
        MIDI_State * midiState = &_midiStates[channel];
        for (int i = 0; i < 128; i++)
        {
            midiState->_controllerValues[i] = getDefaultControllerValue(channel - 1, i);
            midiState->_controllerValueIsRelative[i] = true; // Default is true, until an "absolute" value is encountered
            midiState->_controllerValueIsRelativeCounter[i] = 0;
            midiState->_polyPressureValues[i] = 0;
            midiState->_noteOffVelocities[i] = -1;
        }
        midiState->_bendValue = 0.0f;
        midiState->_bendSensitivityValue = 2.0f;
        midiState->_modulationDepthRange = 64;
        for (volatile int &offset : midiState->_generatorOffsets)
            offset = 0;
        midiState->_monoPressureValue = 0;
        midiState->_rpnMSBparameter = 0;
        midiState->_rpnLSBparameter = 0;
        midiState->_rpnMSBvalue = 0;
        midiState->_rpnLSBvalue = 0;
        midiState->_rpnIsRegistered = false;
    }

    _midiMode = MIDI_MODE_GS;
    for (int channel = 0; channel < 16; channel++)
        resetSfeState(channel);

    // Initial ranges of the pitch bend in the MPE zones
    for (float &bend : _mpeBends)
        bend = 0.0f;
    if (_isMpeEnabled)
    {
        for (int zone = 0; zone < 2; zone++)
        {
            _mpeZones[zone].masterRange = MPE_MASTER_RANGE;
            _mpeZones[zone].memberRange = MPE_MEMBER_RANGE;
            updateMpeZone(zone, false);
        }
    }
}

void MidiProcessor::setMpeEnabled(bool isEnabled)
{
    if (isEnabled == _isMpeEnabled)
        return;
    _isMpeEnabled = isEnabled;

    // A lower zone of 15 member channels
    resetMpeZone(0);
    resetMpeZone(1);
    resetChannels();
}

void MidiProcessor::resetMpeZone(int zone)
{
    _mpeZones[zone].memberCount = (zone == 0 ? 15 : 0);
    _mpeZones[zone].masterRange = MPE_MASTER_RANGE;
    _mpeZones[zone].memberRange = MPE_MEMBER_RANGE;
}

int MidiProcessor::getMpeZone(int channel, bool &isMaster)
{
    isMaster = false;
    if (!_isMpeEnabled || channel < 0 || channel > 15)
        return -1;
    int lowerCount = _mpeZones[0].memberCount;
    if (lowerCount > 0 && channel <= lowerCount)
    {
        isMaster = (channel == 0);
        return 0;
    }
    int upperCount = _mpeZones[1].memberCount;
    if (upperCount > 0 && channel >= 15 - upperCount)
    {
        isMaster = (channel == 15);
        return 1;
    }
    return -1;
}

// Sensitivity of the pitch bend from a range in hundredths of semitone, as the RPN 0 gives it
static float toSensitivity(int range)
{
    return static_cast<float>(range / 100) + 0.01f * static_cast<float>(range % 100);
}

static int toRpnValue(int range)
{
    return ((range / 100) << 7) | (range % 100);
}

void MidiProcessor::updateMpeChannel(int channel, bool notify)
{
    bool isMaster;
    int zone = getMpeZone(channel, isMaster);
    float bend = _mpeBends[channel];
    int range = 200; // Channel not in a zone anymore
    if (zone >= 0)
    {
        // The pitch bend of the master channel is added to the one of the member channel: the sensitivity is the sum of
        // both ranges
        const MpeZone &mpeZone = _mpeZones[zone];
        range = isMaster ? mpeZone.masterRange : mpeZone.memberRange + mpeZone.masterRange;
        if (!isMaster)
        {
            int masterChannel = (zone == 0 ? 0 : 15);
            bend = range == 0 ? 0.0f : static_cast<float>(
                (static_cast<double>(_mpeBends[channel]) * mpeZone.memberRange +
                 static_cast<double>(_mpeBends[masterChannel]) * mpeZone.masterRange) / range);
        }
    }

    MIDI_State * midiState = &_midiStates[channel + 1];
    float sensitivity = toSensitivity(range);
    if (midiState->_bendSensitivityValue != sensitivity)
    {
        midiState->_bendSensitivityValue = sensitivity;
        if (notify && _listener != nullptr)
            _listener->processRPNChanged(channel, 0, toRpnValue(range), true, 4);
    }
    if (midiState->_bendValue != bend)
    {
        midiState->_bendValue = bend;
        if (notify && _listener != nullptr)
            _listener->processBendChanged(channel, bend);
    }
}

void MidiProcessor::updateMpeZone(int zone, bool notify)
{
    int count = _mpeZones[zone].memberCount;
    if (count == 0)
        return;
    if (zone == 0)
    {
        for (int channel = 0; channel <= count; channel++)
            updateMpeChannel(channel, notify);
    }
    else
    {
        for (int channel = 15 - count; channel <= 15; channel++)
            updateMpeChannel(channel, notify);
    }
}

void MidiProcessor::processMidiMessage(const unsigned char * message, size_t length, bool external)
{
    if (length < 2)
        return;

    if (message[0] == 0xF0)
    {
        processSystemExclusive(message, length);
        return;
    }

    int channel = message[0] & 0x0F;
    switch (message[0] & 0xF0)
    {
    case 0x80: // NOTE OFF
        // First message is the note, second is velocity
        processKeyOff(channel, message[1], length >= 3 ? message[2] : DEFAULT_NOTE_OFF_VELOCITY);
        break;
    case 0x90: // NOTE ON
        // First message is the note, second is velocity
        if (length < 3)
            return;
        if (message[2] == 0)
            processKeyOff(channel, message[1], DEFAULT_NOTE_OFF_VELOCITY);
        else
            processKeyOn(channel, message[1], message[2]);
        break;
    case 0xA0: // AFTERTOUCH
        // First message is the note, second is the pressure
        if (length >= 3)
            processPolyPressureChanged(channel, message[1], message[2]);
        break;
    case 0xB0: // CONTROLLER CHANGE
        // First message is the controller number, second is its value
        if (length >= 3)
            processControllerChanged(external, channel, message[1], message[2]);
        break;
    case 0xC0: // PROGRAM CHANGED
        // First message is the program number
        processProgramChanged(channel, message[1]);
        break;
    case 0xD0: // MONO PRESSURE
        // First message is the global pressure
        processMonoPressureChanged(channel, message[1]);
        break;
    case 0xE0: // BEND
        // First message is the value
        if (length >= 3)
            processBendChanged(channel, (static_cast<float>((message[2] << 7) | message[1]) - 8192.0f) / 8192.0f);
        break;
    default:
        break;
    }
}

void MidiProcessor::processControllerChanged(bool external, int channel, int numController, int value)
{
    int initialValue = value;
    MIDI_State * midiState = &_midiStates[channel + 1];
    Sustain_State * sustainState = &_sustainStates[channel + 1];

    const bool isSfe = usesSfeRules(channel);
    if (numController == 0 && channel == 9 && !isSfe)
        return; // Ignored: keep bank 128 on channel 10 (percussions)

    if (external)
    {
        if (midiState->_controllerValueIsRelative[numController])
        {
            // Convert a possible relative value
            if (value == 126 || value == 62) // -2
                value = midiState->_controllerValues[numController] - 2;
            else if (value == 127 || value == 63) // -1
                value = midiState->_controllerValues[numController] - 1;
            else if (value == 1 || value == 65) // +1
                value = midiState->_controllerValues[numController] + 1;
            else if (value == 2 || value == 66) // +2
                value = midiState->_controllerValues[numController] + 2;
            else
            {
                // Not a relative value
                midiState->_controllerValueIsRelative[numController] = false;
                midiState->_controllerValueIsRelativeCounter[numController] = 0;
            }
        }
        else
        {
            // Possibly switch to the relative mode
            if (value == 127 || value == 126 || value == 63 || value == 62 ||
                value == 1 || value == 2 || value == 65 || value == 66)
            {
                midiState->_controllerValueIsRelativeCounter[numController]++;
                if (midiState->_controllerValueIsRelativeCounter[numController] > 3)
                {
                    // Following values will be considered relative
                    midiState->_controllerValueIsRelative[numController] = true;
                }
            }
            else
                midiState->_controllerValueIsRelativeCounter[numController] = 0;
        }
    }

    // Limits
    if (value < 0)
        value = 0;
    if (value > 127)
        value = 127;

    if (isSfe && processSfeController(channel, numController, value))
        return;

    // Update the current channel
    midiState->_controllerValues[numController] = value;

    if ((numController >= 96 && numController <= 101) || numController == 6 || numController == 38)
    {
        // (N)RPN reception
        if (numController == 101 || numController == 99)
        {
            // Full parameter not known yet
            midiState->_rpnIsRegistered = (numController == 101);
            midiState->_rpnMSBparameter = value;
        }
        else if (numController == 100 || numController == 98)
        {
            // No value yet
            midiState->_rpnIsRegistered = (numController == 100);
            midiState->_rpnLSBparameter = value;
            processRPNChanged(channel,
                              midiState->_rpnMSBparameter << 7 | midiState->_rpnLSBparameter,
                              0, midiState->_rpnIsRegistered, 2);
        }
        else if (numController == 6)
        {
            // Coarse value
            midiState->_rpnMSBvalue = value;
            processRPNChanged(channel,
                              midiState->_rpnMSBparameter << 7 | midiState->_rpnLSBparameter,
                              value, midiState->_rpnIsRegistered, 3);
        }
        else if (numController == 38)
        {
            // Fine value
            processRPNChanged(channel,
                              midiState->_rpnMSBparameter << 7 | midiState->_rpnLSBparameter,
                              midiState->_rpnMSBvalue << 7 | value,
                              midiState->_rpnIsRegistered, 4);
        }
        else if (numController == 96)
        {
            // Increment
            processRPNChanged(channel,
                              midiState->_rpnMSBparameter << 7 | midiState->_rpnLSBparameter,
                              value, midiState->_rpnIsRegistered, 5);
        }
        else if (numController == 97)
        {
            // Decrement
            processRPNChanged(channel,
                              midiState->_rpnMSBparameter << 7 | midiState->_rpnLSBparameter,
                              value, midiState->_rpnIsRegistered, 6);
        }
        return;
    }
    else if (numController == 64)
    {
        // Sustain pedal
        if (value >= 64 && !sustainState->_isSustainOn)
        {
            sustainState->_isSustainOn = true;

            // All current keys are now sustained
            for (int key = 0; key < 128; key++)
                sustainState->_sustainedKeys[key] = sustainState->_currentKeys[key] || sustainState->_sostenutoMemoryKeys[key];
        }
        else if (value < 64 && sustainState->_isSustainOn)
        {
            sustainState->_isSustainOn = false;

            // Remove all keys that have been previously sustained
            beginKeyBatch(channel);
            for (int key = 0; key < 128; key++)
            {
                if (sustainState->_sustainedKeys[key])
                {
                    sustainState->_sustainedKeys[key] = false;

                    // And release them if they are not currently triggered or held by the sostenuto
                    if (!sustainState->_currentKeys[key] && !sustainState->_sostenutoMemoryKeys[key])
                        releaseKey(channel, key, -1);
                }
            }
            endKeyBatch(channel);
        }
    }
    else if (numController == 66)
    {
        // Sostenuto pedal
        if (value >= 64 && !sustainState->_isSostenutoOn)
        {
            sustainState->_isSostenutoOn = true;

            // All current keys are now held by the sostenuto
            for (int key = 0; key < 128; key++)
                sustainState->_sostenutoMemoryKeys[key] = sustainState->_currentKeys[key] || sustainState->_sustainedKeys[key];
        }
        else if (value < 64 && sustainState->_isSostenutoOn)
        {
            sustainState->_isSostenutoOn = false;

            // Remove all keys that have been held by the sostenuto pedal
            beginKeyBatch(channel);
            for (int key = 0; key < 128; key++)
            {
                if (sustainState->_sostenutoMemoryKeys[key])
                {
                    sustainState->_sostenutoMemoryKeys[key] = false;

                    // And release them if they are not currently triggered or activated by the sustain
                    if (!sustainState->_currentKeys[key] && !sustainState->_sustainedKeys[key])
                        releaseKey(channel, key, -1);
                }
            }
            endKeyBatch(channel);
        }
    }
    else if (numController == 120)
    {
        // All sound off: clear the sustain state
        memset(sustainState, 0, sizeof(Sustain_State));
    }

    // Process the controller change for the current channel
    bool consumed = _listener != nullptr && _listener->processControllerChanged(channel, numController, value);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processControllerChanged(external, -1, numController, initialValue);

    // In case the listener does not support CC120 / CC123
    if (numController == 120)
    {
        // All sound off: clear the sustain state and stop all notes
        beginKeyBatch(channel);
        for (int key = 0; key < 128; key++)
            releaseKey(channel, key, -1);
        endKeyBatch(channel);
    }
    else if (numController == 123)
    {
        // All notes off: stop all keys that are not held by the sustain or sostenuto pedal
        beginKeyBatch(channel);
        for (int key = 0; key < 128; key++)
        {
            if (!sustainState->_sostenutoMemoryKeys[key] && !sustainState->_sustainedKeys[key])
                releaseKey(channel, key, -1);
        }
        endKeyBatch(channel);
    }

    // MPE: a controller of a master channel is repeated on its member channels, except the timbre (a dimension of each
    // note) and the bank
    bool isMaster;
    int zone = getMpeZone(channel, isMaster);
    if (zone >= 0 && isMaster && numController != 74 && numController != 0 && numController != 32)
    {
        int count = _mpeZones[zone].memberCount;
        for (int member = (zone == 0 ? 1 : 15 - count); member <= (zone == 0 ? count : 14); member++)
            processControllerChanged(false, member, numController, value);
    }
}

void MidiProcessor::processKeyOn(int channel, int key, int vel)
{
    Sustain_State * sustainState = &_sustainStates[channel + 1];

    // Initialize the poly pressure value, no note-off yet
    if (!usesSfeRules(channel))
        _midiStates[channel + 1]._polyPressureValues[key] = vel;
    _midiStates[channel + 1]._noteOffVelocities[key] = -1;

    // Possibly stop the sound if the key is already on: still pressed (as FluidSynth, otherwise the notes would pile
    // up), or held by the sustain or the sostenuto pedal
    bool stopFirst = sustainState->_currentKeys[key] || sustainState->_sustainedKeys[key] ||
                     sustainState->_sostenutoMemoryKeys[key];

    // Key currently activated
    sustainState->_currentKeys[key] = true;

    // Possibly add it to the sustain
    if (sustainState->_isSustainOn)
        sustainState->_sustainedKeys[key] = true;

    // Process the change for the current channel
    bool consumed = false;
    if (_listener != nullptr)
        consumed = stopFirst ? _listener->processKeyRestarted(channel, key, vel) : _listener->processKey(channel, key, vel);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processKeyOn(-1, key, vel);
}

void MidiProcessor::beginKeyBatch(int channel)
{
    if (_listener != nullptr)
        _listener->beginKeyBatch(channel);
}

void MidiProcessor::endKeyBatch(int channel)
{
    if (_listener != nullptr)
        _listener->endKeyBatch(channel);
}

void MidiProcessor::processKeyOff(int channel, int key, int vel)
{
    // Velocity of the note-off, kept until the key is pressed again (also when a pedal holds the key)
    _midiStates[channel + 1]._noteOffVelocities[key] = vel;
    releaseKey(channel, key, vel);
}

void MidiProcessor::releaseKey(int channel, int key, int vel)
{
    Sustain_State * sustainState = &_sustainStates[channel + 1];

    // Key currently deactivated
    sustainState->_currentKeys[key] = false;

    // Release the key if it is not currently sustained or held by the sostenuto
    bool consumed = false;
    if (!sustainState->_sostenutoMemoryKeys[key] && !sustainState->_sustainedKeys[key])
        consumed = _listener != nullptr && _listener->processKey(channel, key, 0);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
    {
        if (vel >= 0)
            processKeyOff(-1, key, vel);
        else
            releaseKey(-1, key, -1);
    }
}

void MidiProcessor::processPolyPressureChanged(int channel, int key, int pressure)
{
    // Update the current channel state
    _midiStates[channel + 1]._polyPressureValues[key] = pressure;

    bool consumed = _listener != nullptr && _listener->processPolyPressureChanged(channel, key, pressure);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processPolyPressureChanged(-1, key, pressure);
}

void MidiProcessor::processMonoPressureChanged(int channel, int value)
{
    // Update the current channel state
    _midiStates[channel + 1]._monoPressureValue = value;

    bool consumed = _listener != nullptr && _listener->processMonoPressureChanged(channel, value);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processMonoPressureChanged(-1, value);
}

void MidiProcessor::processBendChanged(int channel, float value)
{
    // MPE: the pitch bend of a master channel is added to the ones of its member channels
    bool isMaster;
    int zone = getMpeZone(channel, isMaster);
    if (zone >= 0)
    {
        _mpeBends[channel] = value;
        if (isMaster)
            updateMpeZone(zone, true);
        else
            updateMpeChannel(channel, true);
        return;
    }
    if (_isMpeEnabled && channel >= 0 && channel <= 15)
        _mpeBends[channel] = value; // Kept if the channel goes into a zone

    // Update the current channel state
    _midiStates[channel + 1]._bendValue = value;

    bool consumed = _listener != nullptr && _listener->processBendChanged(channel, value);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processBendChanged(-1, value);
}

void MidiProcessor::processRPNChanged(int channel, int parameter, int value, bool isRegistered, int trigger)
{
    if (_isMpeEnabled && isRegistered && parameter == 6 && trigger == 3 && (channel == 0 || channel == 15))
    {
        // MPE configuration message: number of member channels of a zone, the other zone being reduced if they overlap.
        // The ranges of the pitch bend are back to their initial values.
        int zone = (channel == 0 ? 0 : 1);
        _mpeZones[zone].memberCount = value > 15 ? 15 : value;
        _mpeZones[zone].masterRange = MPE_MASTER_RANGE;
        _mpeZones[zone].memberRange = MPE_MEMBER_RANGE;
        if (_mpeZones[0].memberCount + _mpeZones[1].memberCount > 14)
            _mpeZones[1 - zone].memberCount = _mpeZones[zone].memberCount >= 14 ? 0 : 14 - _mpeZones[zone].memberCount;
        for (int i = 0; i < 16; i++)
            updateMpeChannel(i, true);
        return;
    }

    bool isMaster;
    int zone = getMpeZone(channel, isMaster);
    if (zone >= 0 && isRegistered && parameter == 0 && (trigger == 3 || trigger == 4))
    {
        // MPE: range of the pitch bend of the master channel, or of all member channels
        int range = (trigger == 3) ? value * 100 : (value >> 7) * 100 + (value & 0x7F);
        if (isMaster)
            _mpeZones[zone].masterRange = range;
        else
            _mpeZones[zone].memberRange = range;
        updateMpeZone(zone, true);
        return;
    }

    // Possibly update the bend sensitivity value
    if (isRegistered && parameter == 0 && trigger == 4)
        _midiStates[channel + 1]._bendSensitivityValue = static_cast<float>(value >> 7) + 0.01f * static_cast<float>(value & 0x7F);

    bool consumed = _listener != nullptr && _listener->processRPNChanged(channel, parameter, value, isRegistered, trigger);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processRPNChanged(-1, parameter, value, isRegistered, trigger);
}

void MidiProcessor::processProgramChanged(int channel, uint8_t preset)
{
    if (usesSfeRules(channel))
    {
        _sfeStates[channel].program = preset;
        selectSfePreset(channel);
        return;
    }

    // Compute the corresponding bank for the current channel
    uint16_t bankNumber = 256 * _midiStates[channel + 1]._controllerValues[32] +
                          _midiStates[channel + 1]._controllerValues[0];

    bool consumed = _listener != nullptr && _listener->processProgramChanged(channel, bankNumber, preset);

    // And possibly update channel -1 if the change has not been consumed
    if (channel != -1 && !consumed)
        processProgramChanged(-1, preset);
}

void MidiProcessor::stopAll()
{
    // Release all keys sustained or held by the sostenuto
    memset((Sustain_State *)_sustainStates, 0, 17 * sizeof(Sustain_State));
    for (int key = 0; key < 128; key++)
        releaseKey(-1, key, -1);
}

int MidiProcessor::getDefaultControllerValue(int channel, int controllerNumber)
{
    // The same for all soundfonts: MIDI convention for the volume (100), the expression, the balance and the pan, neutral
    // position (64) for the controllers changing a sound in both directions (resonance, release, attack, brightness,
    // decay, vibrato rate, depth and delay, general purpose 6 and 8), reverb send of GM2, GS and XG (40), bank of the
    // percussions (channel 10), otherwise 0
    switch (controllerNumber)
    {
    case 0:
        return channel == 9 ? 128 : 0;
    case 7:
        return 100;
    case 11:
        return 127;
    case 8: case 10:
    case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78:
    case 81: case 83:
        return 64;
    case 91:
        return 40;
    default:
        return 0;
    }
}

void MidiProcessor::setBendSensitivityValue(int channel, float value)
{
    _midiStates[channel + 1]._bendSensitivityValue = value;
}

int MidiProcessor::getControllerValue(int channel, int controllerNumber)
{
    return _midiStates[channel + 1]._controllerValues[controllerNumber];
}

float MidiProcessor::getBendValue(int channel)
{
    return _midiStates[channel + 1]._bendValue;
}

float MidiProcessor::getBendSensitivityValue(int channel)
{
    return _midiStates[channel + 1]._bendSensitivityValue;
}

int MidiProcessor::getModulationDepthRange(int channel)
{
    return _midiStates[channel + 1]._modulationDepthRange;
}

int MidiProcessor::getGeneratorOffset(int channel, int generator)
{
    return generator >= 0 && generator <= champ_variationEffectsSend ? _midiStates[channel + 1]._generatorOffsets[generator] : 0;
}

int MidiProcessor::getMonoPressure(int channel)
{
    return _midiStates[channel + 1]._monoPressureValue;
}

int MidiProcessor::getPolyPressure(int channel, int key)
{
    return _midiStates[channel + 1]._polyPressureValues[key];
}

int MidiProcessor::getNoteOffVelocity(int channel, int key)
{
    return _midiStates[channel + 1]._noteOffVelocities[key];
}
