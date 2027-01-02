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

#ifndef SFERULES_H
#define SFERULES_H

#include <algorithm>
#include <cmath>
#include <vector>
#include "attributetypes.h"
#include "sfecurve.h"

// Rules of the SFe format about the generators, for reading and writing the files
class SfeRules
{
public:
    // Flag of a generator number: the zone must be ignored if the generator is unknown
    static const uint16_t FLAG_REQUIRED = 0x8000;

    // True for the generators having a value (neither the indexes of an instrument or a sample, nor the unused numbers)
    static bool isGenerator(int champ)
    {
        switch (champ)
        {
        case champ_unused1: case champ_unused2: case champ_unused3: case champ_unused4: case champ_unused5:
        case champ_reserved1: case champ_reserved2: case champ_reserved3: case champ_endOper:
        case champ_instrument: case champ_sampleID:
            return false;
        default:
            return champ >= 0 && champ <= champ_variationEffectsSend;
        }
    }

    // True for the generators that are not allowed in the zones of a preset
    static bool isInstrumentOnly(int champ)
    {
        switch (champ)
        {
        case champ_startAddrsOffset: case champ_endAddrsOffset: case champ_startloopAddrsOffset: case champ_endloopAddrsOffset:
        case champ_startAddrsCoarseOffset: case champ_endAddrsCoarseOffset: case champ_startloopAddrsCoarseOffset:
        case champ_endloopAddrsCoarseOffset: case champ_keynum: case champ_velocity: case champ_sampleModes:
        case champ_exclusiveClass: case champ_overridingRootKey:
        case champ_filterType: case champ_modLfoWaveform: case champ_vibLfoWaveform: case champ_ignoreNoteOff:
            return true;
        default:
            return false;
        }
    }

    // True if a modulator must be ignored, at the instrument (or default modulators) or preset level: unknown or reserved
    // values, missing or invalid curve. The modulators linked to another one are allowed, as in the sf2 files.
    static bool isModulatorIgnored(const ModulatorData &modulator, bool isPreset, const std::vector<SfeCurve> &curves);

    // True if two modulators are identical (everything but the amount), with the curves of their sources: two curves are the same
    // if they have the same points
    static bool areModulatorsIdentical(const ModulatorBase &modulator1, const uint32_t curves1[2], const ModulatorBase &modulator2,
                                       const uint32_t curves2[2], const std::vector<SfeCurve> &curves);

    // Output of a source (from 0 or -1 to 1) for a value from 0 to 16384, the curve being used if its type is custom
    static double getSourceOutput(const SFModulator &source, double value, const SfeCurve * curve);

    // Value of a source from 0 to 16384, for a 7-bit (at most 16256) and a 14-bit (at most 16383) MIDI value: the scale
    // is the one of the sf2 files, the center being exact
    static double fromMidi7(int value) { return 128.0 * std::max(0, std::min(127, value)); }
    static double fromMidi14(int value) { return std::max(0, std::min(16383, value)); }

    // Offset added to a generator by the non-registered parameters of the sf2 format (sf2 section 9.6), for a value from
    // 0 to 16383: 0 if the generator cannot be changed that way
    static int getGeneratorOffset(int champ, int value);

    // Initial attenuation: true centibels in an SFe file, multiplied by 0.4 by the synthesizers in an sf2 file. The soundfonts
    // are always in the unit of sf2 once read: a value written again is the one of the file.
    static int16_t attenuationFromSfe(int16_t value)
    {
        return static_cast<int16_t>(std::max(-32768L, std::min(32767L, std::lround(value * 2.5))));
    }
    static int16_t attenuationToSfe(int16_t value)
    {
        return static_cast<int16_t>(std::lround(value * 0.4));
    }
};

#endif // SFERULES_H
