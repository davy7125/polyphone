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

#ifndef SFEPARAMETERS_H
#define SFEPARAMETERS_H

#include <atomic>
#include "attributetypes.h"
class ISynthZone;

// Values of the generators of a voice playing an SFe soundfont, in the units of the SFe files (true centibels for the
// attenuation). The rules are not the ones of sf2 (ModulatedParameter): the instrument and preset values are added and saturate,
// then the modulations are added without limit, the limits of each generator being applied once at the end.
class SfeParameters
{
public:
    // Generators until variationEffectsSend
    static const int COUNT = champ_variationEffectsSend + 1;

    SfeParameters();

    // Values of the zones (possibly null for the preset), then the modulations are added and the final values computed.
    // An offset is a modulation that is always present, for any generator (0 by default).
    void initialize(ISynthZone * instGlobalZone, ISynthZone * instZone, ISynthZone * prstGlobalZone, ISynthZone * prstZone);
    void setOffset(int champ, int value)
    {
        if (champ >= 0 && champ < COUNT)
            _offsets[champ].store(static_cast<float>(value), std::memory_order_relaxed);
    }
    void clearModulations();
    void addModulation(int champ, float value) { _modulations[champ] += value; }
    void update();

    // Final value
    float get(AttributeType champ) const { return _values[champ]; }
    int getInteger(AttributeType champ) const { return static_cast<int>(_values[champ]); } // Truncated toward zero

    // Sum of the values of the zones, without the modulations
    int getBaseValue(AttributeType champ) const { return _baseValues[champ]; }

    // Duration in seconds of a delay, attack, hold or fade time, -32768 being 0 s, and of another time
    float getTime(AttributeType champ) const;

    // Value in the units of ModulatedParameter::getRealValue (seconds, Hz, dB, %), for what does not depend on the format
    float getRealValue(AttributeType champ) const;

private:
    struct Limits
    {
        int16_t defaultValue;
        int16_t min;
        int16_t max;
    };
    static const Limits LIMITS[COUNT];

    int16_t _baseValues[COUNT];
    std::atomic<float> _offsets[COUNT]; // Written by the thread receiving the MIDI events
    float _modulations[COUNT];
    float _values[COUNT];
};

#endif // SFEPARAMETERS_H
