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


#ifndef SFZPARAMETER_H
#define SFZPARAMETER_H

#include <functional>
#include <string>

// Settings of the reading of an sfz file
struct SfzContext
{
    // Path of the samples in the directory of the file (opcode default_path)
    std::string defaultPath;

    // Key number of a name (lower case) or of a number, -1 if not valid
    std::function<int(const std::string &)> getKeyNumber;

    // Opcode not supported (name without "_" and value), possibly null
    std::function<void(const std::string &, const std::string &)> onUnsupportedOpcode;
};

// Opcode of an sfz file, with its value converted
class SfzParameter
{
public:
    enum OpCode
    {
        op_unknown,
        op_sample,
        op_key,
        op_keyMin,
        op_keyMax,
        op_velMin,
        op_velMax,
        op_chanMin,
        op_chanMax,
        op_rootKey,
        op_exclusiveClass,
        op_off_by,
        op_tuningFine,
        op_tuningCoarse,
        op_delay,
        op_offset,
        op_end,
        op_loop_start,
        op_loop_end,
        op_loop_mode,
        op_loop_type,
        op_trigger,
        op_volume,
        op_pan,
        op_width,
        op_position,
        op_tuningScale,
        op_chorus,
        op_reverb,
        op_effect3,

        // Filter
        op_filterType,
        op_filterFreq,
        op_filterQ,
        op_fil_veltrack,
        op_fil_keytrack,
        op_fil_keycenter,

        // Envelop volume
        op_amp_veltrack,
        op_amp_velcurve_1,
        op_amp_velcurve_127,
        op_ampeg_delay,
        op_ampeg_attack,
        op_ampeg_hold,
        op_ampeg_decay,
        op_ampeg_sustain,
        op_ampeg_release,
        op_noteToVolEnvHold,
        op_noteToVolEnvDecay,

        // LFO volume
        op_modLFOdelay,
        op_modLFOfreq,
        op_modLFOfade,
        op_modLFOtoVolume,

        // Envelop pitch
        op_pitcheg_delay,
        op_pitcheg_attack,
        op_pitcheg_hold,
        op_pitcheg_decay,
        op_pitcheg_sustain,
        op_pitcheg_release,
        op_noteToModEnvHold,
        op_noteToModEnvDecay,
        op_modEnvToTon,

        // LFO pitch
        op_vibLFOdelay,
        op_vibLFOfreq,
        op_vibLFOfade,
        op_vibLFOtoTon,

        // Envelope filter (if equivalent to envelope pitch, or if envelope pitch not used)
        op_fileg_delay,
        op_fileg_attack,
        op_fileg_hold,
        op_fileg_decay,
        op_fileg_sustain,
        op_fileg_release,
        op_modEnvToFilter,
        op_fileg_holdcc133,
        op_fileg_decaycc133,

        // LFO filter (if equivalent to the LFO volume or if LFO volume not used)
        op_filLFOdelay,
        op_filLFOfreq,
        op_filLFOfade,
        op_modLFOtoFilter
    };

    // The context is needed for the opcodes of the sample and of the keys
    SfzParameter(std::string opcode, std::string valeur, const SfzContext * context = nullptr);
    SfzParameter(OpCode opcode, int valeur) :
        _opcode(opcode),
        _intValue(valeur),
        _dblValue(0.)
    {}
    SfzParameter(OpCode opcode, double valeur) :
        _opcode(opcode),
        _intValue(0),
        _dblValue(valeur)
    {}
    SfzParameter(OpCode opcode, const std::string &valeur) :
        _opcode(opcode),
        _intValue(0),
        _dblValue(0),
        _strValue(valeur)
    {}
    OpCode  getOpCode()      const       { return _opcode;   }
    int     getIntValue()    const       { return _intValue; }
    double  getDoubleValue() const       { return _dblValue; }
    std::string getStringValue() const   { return _strValue; }
    void    setIntValue(int value)       { _intValue = value; }
    void    setDoubleValue(double value) { _dblValue = value; }

    // Key number of a name (sfz: C4 = 60) or of a number, -1 if not valid
    static int getDefaultKeyNumber(std::string keyName);

private:
    OpCode  _opcode;
    int     _intValue;
    double  _dblValue;
    std::string _strValue;
};

#endif // SFZPARAMETER_H
