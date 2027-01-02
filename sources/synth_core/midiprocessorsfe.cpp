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
**             Date: 02.01.2027                                           **
***************************************************************************/

// MIDI events of the channels playing an SFe soundfont (class MidiProcessor): specification of SFe 4.0 section 11

#include "midiprocessor.h"
#include <algorithm>
#include <cstring>
#include "sferules.h"

static const int DRUM_CHANNEL = 9;
static const uint8_t NULL_PARAMETER = 127;
static const uint8_t SF2_PARAMETER_MSB = 120; // NRPN of the sf2 format

static bool isDrumBankMsb(int msb)
{
    return msb == 120 || msb == 127;
}

bool MidiProcessor::usesSfeRules(int channel) const
{
    return channel >= 0 && channel < 16 && _listener != nullptr && _listener->usesSfeRules(channel);
}

/// State

void MidiProcessor::resetSfeState(int channel)
{
    SfeState &state = _sfeStates[channel];
    const bool isDrumChannel = (channel == DRUM_CHANNEL);
    const bool isGs = (_midiMode == MIDI_MODE_GM || _midiMode == MIDI_MODE_GS);
    state.program = 0;
    state.bankLsb = 0;
    state.bankMsb = _midiMode == MIDI_MODE_GM2 ? 121 : 0;
    state.isDrum = isDrumChannel && isGs;
    if (isDrumChannel && !isGs)
        state.bankMsb = _midiMode == MIDI_MODE_XG ? 127 : 120;
    resetSfeParameter(channel);
}

void MidiProcessor::resetSfeParameter(int channel)
{
    // No parameter selected
    SfeState &state = _sfeStates[channel];
    state.parameterMsb = state.parameterLsb = NULL_PARAMETER;
    state.isRegistered = true;
    state.dataMsb = state.dataLsb = 0;
    state.generator = 0;
    state.isGeneratorComplete = false;
}

void MidiProcessor::resetSfeChannels(MidiMode mode)
{
    // All sounds stop, and every source of the modulators is back to its initial value
    _midiMode = mode;
    for (int channel = 0; channel < 16; channel++)
    {
        if (!usesSfeRules(channel))
            continue;
        _listener->processControllerChanged(channel, 120, 0);

        memset(&_sustainStates[channel + 1], 0, sizeof(Sustain_State));
        MIDI_State &midiState = _midiStates[channel + 1];
        for (int i = 0; i < 128; i++)
        {
            midiState._controllerValues[i] = getDefaultControllerValue(channel, i);
            midiState._polyPressureValues[i] = 0;
            midiState._noteOffVelocities[i] = -1;
        }
        midiState._bendValue = 0.0f;
        midiState._bendSensitivityValue = 2.0f;
        midiState._modulationDepthRange = 64;
        for (volatile int &offset : midiState._generatorOffsets)
            offset = 0;
        midiState._monoPressureValue = 0;
        resetSfeState(channel);
        selectSfePreset(channel);
    }
}

void MidiProcessor::selectSfePreset(int channel)
{
    SfeState &state = _sfeStates[channel];
    if ((_midiMode == MIDI_MODE_XG || _midiMode == MIDI_MODE_GM2) && state.isDrum)
    {
        // The flag is not used in these modes
        state.isDrum = false;
        state.bankLsb = 0;
        state.bankMsb = _midiMode == MIDI_MODE_XG ? 127 : 120;
    }
    const uint16_t bank = static_cast<uint16_t>((state.bankLsb << 8) | (state.isDrum ? 0x80 : 0) | state.bankMsb);
    _listener->processProgramChanged(channel, bank, state.program);
}

/// Controllers

bool MidiProcessor::processSfeController(int channel, int num, int value)
{
    SfeState &state = _sfeStates[channel];
    switch (num)
    {
    case 0: case 32:
        // Bank
        if (_midiMode != MIDI_MODE_GM)
            setBank(channel, num == 0, value);
        return true;

    // Registered (100, 101) and non-registered (98, 99) parameters
    case 98: case 99: case 100: case 101:
        state.isRegistered = (num >= 100);
        if (num == 99 || num == 101)
            state.parameterMsb = static_cast<uint8_t>(value);
        else
            state.parameterLsb = static_cast<uint8_t>(value);
        if (!state.isRegistered && state.parameterMsb == SF2_PARAMETER_MSB)
        {
            // NRPN of the sf2 format: the data entry LSB is kept
            if (num == 98)
                selectSfeGenerator(channel, value);
            else
            {
                state.generator = 0;
                state.isGeneratorComplete = false;
            }
        }
        else
            state.dataMsb = state.dataLsb = 0;
        return true;
    case 6:
        state.dataMsb = static_cast<uint8_t>(value);
        processSfeData(channel, true);
        return true;
    case 38:
        state.dataLsb = static_cast<uint8_t>(value);
        processSfeData(channel, false);
        return true;
    case 96: case 97:
        return true; // Not defined

    case 120:
        // All sound off
        memset(&_sustainStates[channel + 1], 0, sizeof(Sustain_State));
        _listener->processControllerChanged(channel, 120, value);
        return true;
    case 121: {
        // Reset all controllers (RP-015). The modulators still follow the values: the changes are notified.
        processBendChanged(channel, 0.0f);
        processMonoPressureChanged(channel, 0);
        for (int key = 0; key < 128; key++)
            if (_midiStates[channel + 1]._polyPressureValues[key] != 0)
                processPolyPressureChanged(channel, key, 0);
        static const int ZERO_CONTROLLERS[] = { 1, 64, 65, 66, 67 };
        for (int controller : ZERO_CONTROLLERS)
            processControllerChanged(false, channel, controller, 0);
        processControllerChanged(false, channel, 11, 127);
        resetSfeParameter(channel);
        return true;
    }
    case 123: case 124: case 125: case 126: case 127: {
        // All notes off, also for the omni and mono messages: the pedals still hold the notes, except the ones of the zones
        // ignoring the note-offs (released by the listener)
        Sustain_State * sustainState = &_sustainStates[channel + 1];
        beginKeyBatch(channel);
        for (int key = 0; key < 128; key++)
            if (sustainState->_currentKeys[key])
                releaseKey(channel, key, -1);
        endKeyBatch(channel);
        _listener->processControllerChanged(channel, 123, 0);
        return true;
    }
    default:
        return false;
    }
}

void MidiProcessor::setBank(int channel, bool isMsb, int value)
{
    // The channel 10 is kept in the banks of the drums in XG
    SfeState &state = _sfeStates[channel];
    if (!isMsb)
        state.bankLsb = static_cast<uint8_t>(value);
    else if (_midiMode != MIDI_MODE_XG || channel != DRUM_CHANNEL || isDrumBankMsb(value) || value == 126)
        state.bankMsb = static_cast<uint8_t>(value);
}

void MidiProcessor::selectSfeGenerator(int channel, int value)
{
    // A value from 0 to 99 is the end of a number, after the possible hundreds, thousands and tens of thousands
    SfeState &state = _sfeStates[channel];
    if (value > 102)
        return;
    if (state.isGeneratorComplete)
        state.generator = 0;
    state.isGeneratorComplete = (value < 100);
    state.generator += value < 100 ? value : (value == 100 ? 100 : (value == 101 ? 1000 : 10000));
    state.generator = std::min(state.generator, 0xFFFF);
}

void MidiProcessor::processSfeData(int channel, bool isMsb)
{
    const SfeState state = _sfeStates[channel];
    if (state.isRegistered)
    {
        if (state.parameterMsb != 0)
            return;
        if (state.parameterLsb == 0)
            setBendSensitivity(channel, state.dataMsb, state.dataLsb);
        else if (state.parameterLsb == 5)
            setModulationDepthRange(channel, (state.dataMsb << 7) | state.dataLsb);
        return;
    }

    // Non-registered parameters: applied when the MSB is received
    if (_midiMode == MIDI_MODE_GM || !isMsb)
        return;
    if (state.parameterMsb == SF2_PARAMETER_MSB)
    {
        // Offset of a generator, with the last LSB received
        if (state.isGeneratorComplete && state.generator <= champ_variationEffectsSend)
        {
            const int value = (state.dataMsb << 7) | state.dataLsb;
            _midiStates[channel + 1]._generatorOffsets[state.generator] = SfeRules::getGeneratorOffset(state.generator, value);
            _listener->processRPNChanged(channel, (SF2_PARAMETER_MSB << 7) | state.generator, value, false, 4);
        }
        return;
    }

    // Value of a controller
    if (state.parameterMsb != 1)
        return;
    static const uint8_t CONTROLLERS[][2] = {
        { 0x08, 76 }, { 0x09, 77 }, { 0x0A, 78 }, { 0x20, 74 }, { 0x21, 71 }, { 0x63, 73 }, { 0x64, 75 }, { 0x66, 72 }
    };
    for (const uint8_t * controller : CONTROLLERS)
        if (controller[0] == state.parameterLsb)
            processControllerChanged(false, channel, controller[1], state.dataMsb);
}

void MidiProcessor::setBendSensitivity(int channel, int semitones, int cents)
{
    _midiStates[channel + 1]._bendSensitivityValue = static_cast<float>(semitones) + 0.01f * static_cast<float>(cents);
    _listener->processRPNChanged(channel, 0, (semitones << 7) | cents, true, 4);
}

void MidiProcessor::setModulationDepthRange(int channel, int value)
{
    _midiStates[channel + 1]._modulationDepthRange = value;
    _listener->processRPNChanged(channel, 5, value, true, 4);
}

/// System exclusive messages

void MidiProcessor::setPartMode(int channel, int value)
{
    // Channel for the drums or not
    SfeState &state = _sfeStates[channel];
    if (_midiMode == MIDI_MODE_GM || _midiMode == MIDI_MODE_GS)
    {
        state.isDrum = (value != 0);
        state.bankMsb = 0;
        state.program = 0;
        selectSfePreset(channel);
        return;
    }

    if (_midiMode == MIDI_MODE_XG && channel == DRUM_CHANNEL && value == 0)
        return; // Always for the drums
    const bool wasDrum = _listener->isDrumChannel(channel);
    const bool hadDrumBank = isDrumBankMsb(state.bankMsb);
    state.isDrum = false;
    if (value == 0)
        state.bankMsb = _midiMode == MIDI_MODE_GM2 ? 121 : 0;
    else if (!hadDrumBank)
        state.bankMsb = _midiMode == MIDI_MODE_XG ? 127 : 120;
    if (value != 0 && !wasDrum)
        state.program = 0;
    else if (value != 0 && hadDrumBank)
        return; // Nothing changes
    selectSfePreset(channel);
}

void MidiProcessor::processPartParameter(int channel, int controller, int value)
{
    // A pan of 0 (random) is not defined
    if (controller != 10 || value != 0)
        processControllerChanged(false, channel, controller, value);
}

void MidiProcessor::processSystemExclusive(const unsigned char * message, size_t length)
{
    // Without 0xF0 and 0xF7
    if (length < 5 || message[0] != 0xF0)
        return;
    const unsigned char * data = message + 1;
    size_t size = length - 1;
    if (data[size - 1] == 0xF7)
        size--;

    if (data[0] == 0x7E)
    {
        // GM1 System On, GM System Off, GM2 System On
        if (size == 4 && data[2] == 0x09 && data[3] >= 1 && data[3] <= 3)
            resetSfeChannels(data[3] == 1 ? MIDI_MODE_GM : (data[3] == 2 ? MIDI_MODE_GS : MIDI_MODE_GM2));
        return;
    }

    if (data[0] == 0x41 && size >= 9 && data[2] == 0x42 && data[3] == 0x12)
    {
        // GS: address, values and checksum
        const unsigned char * address = data + 4;
        int sum = 0;
        for (size_t i = 4; i < size; i++)
            sum += data[i];
        if (sum % 128 != 0)
            return;
        const size_t valueCount = size - 8;
        const int value = data[7];
        if (address[1] == 0 && address[2] == 0x7F && valueCount == 1)
        {
            if (address[0] == 0x40 && (value == 0 || value == 0x7F))
                resetSfeChannels(MIDI_MODE_GS); // Also for the end of GS
            else if (address[0] == 0 && value <= 1)
                resetSfeChannels(MIDI_MODE_GS);
            return;
        }

        // Parameter of a part: 0 for the channel 10, then the other channels
        const int part = address[1] & 0x0F;
        const int channel = part == 0 ? DRUM_CHANNEL : (part <= DRUM_CHANNEL ? part - 1 : part);
        if (address[0] != 0x40 + 0x10 * _channelGroup || !usesSfeRules(channel))
            return;
        const int parameter = ((address[1] & 0xF0) << 8) | address[2];
        if (parameter == 0x1000)
        {
            if (valueCount == 2)
            {
                setBank(channel, true, value);
                processProgramChanged(channel, data[8]);
            }
            return;
        }
        if (valueCount != 1)
            return;
        switch (parameter)
        {
        case 0x1015: setPartMode(channel, value); break;
        case 0x1019: processPartParameter(channel, 7, value); break;
        case 0x101C: processPartParameter(channel, 10, value); break;
        case 0x1021: processPartParameter(channel, 93, value); break;
        case 0x1022: processPartParameter(channel, 91, value); break;
        case 0x102C: processPartParameter(channel, 94, value); break;
        case 0x1030: processPartParameter(channel, 76, value); break;
        case 0x1031: processPartParameter(channel, 77, value); break;
        case 0x1032: processPartParameter(channel, 74, value); break;
        case 0x1033: processPartParameter(channel, 71, value); break;
        case 0x1034: processPartParameter(channel, 73, value); break;
        case 0x1035: processPartParameter(channel, 75, value); break;
        case 0x1036: processPartParameter(channel, 72, value); break;
        case 0x1037: processPartParameter(channel, 78, value); break;
        case 0x2004: setModulationDepthRange(channel, (64 * value + 5) / 10); break;
        case 0x2010: setBendSensitivity(channel, std::max(0, std::min(24, value - 64)), 0); break;
        case 0x4000: setBank(channel, false, value); break;
        default: break;
        }
        return;
    }

    if (data[0] == 0x43 && size == 7 && (data[1] & 0xF0) == 0x10 && data[2] == 0x4C)
    {
        // XG: address and value
        const unsigned char * address = data + 3;
        const int value = data[6];
        if (address[0] == 0 && address[1] == 0)
        {
            if ((address[2] == 0x7E || address[2] == 0x7F) && value == 0)
                resetSfeChannels(MIDI_MODE_XG);
            return;
        }
        const int channel = address[1] - 16 * _channelGroup;
        if (address[0] != 0x08 || !usesSfeRules(channel))
            return;
        switch (address[2])
        {
        case 0x01: setBank(channel, true, value); break;
        case 0x02: setBank(channel, false, value); break;
        case 0x03: processProgramChanged(channel, static_cast<uint8_t>(value)); break;
        case 0x07: setPartMode(channel, value); break;
        case 0x0B: processPartParameter(channel, 7, value); break;
        case 0x0E: processPartParameter(channel, 10, value); break;
        case 0x12: processPartParameter(channel, 93, value); break;
        case 0x13: processPartParameter(channel, 91, value); break;
        case 0x14: processPartParameter(channel, 94, value); break;
        case 0x15: processPartParameter(channel, 76, value); break;
        case 0x16: processPartParameter(channel, 77, value); break;
        case 0x17: processPartParameter(channel, 78, value); break;
        case 0x18: processPartParameter(channel, 74, value); break;
        case 0x19: processPartParameter(channel, 71, value); break;
        case 0x1A: processPartParameter(channel, 73, value); break;
        case 0x1B: processPartParameter(channel, 75, value); break;
        case 0x1C: processPartParameter(channel, 72, value); break;
        case 0x20: setModulationDepthRange(channel, (64 * std::min(value, 40) + 5) / 10); break;
        case 0x23: setBendSensitivity(channel, std::max(0, std::min(24, value - 64)), 0); break;
        default: break;
        }
    }
}
