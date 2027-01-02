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

#include "sfeparameters.h"
#include <cmath>
#include "isynthsoundfont.h"
#include "sferules.h"

static const int16_t ZERO_TIME = -32768;
static const int16_t SHORTEST_TIME = -12000; // 1 ms

// Default value, minimum and maximum (specification of SFe 4.0 section 7.1.2, and sf2 section 8.1.3)
const SfeParameters::Limits SfeParameters::LIMITS[COUNT] = {
    { 0, -32768, 32767 },           // 0 startAddrsOffset
    { 0, -32768, 32767 },           // 1 endAddrsOffset
    { 0, -32768, 32767 },           // 2 startloopAddrsOffset
    { 0, -32768, 32767 },           // 3 endloopAddrsOffset
    { 0, -32768, 32767 },           // 4 startAddrsCoarseOffset
    { 0, -12000, 12000 },           // 5 modLfoToPitch
    { 0, -12000, 12000 },           // 6 vibLfoToPitch
    { 0, -12000, 12000 },           // 7 modEnvToPitch
    { 13500, -32768, 32767 },       // 8 initialFilterFc: only the final cutoff is limited
    { 0, 0, 960 },                  // 9 initialFilterQ
    { 0, -12000, 12000 },           // 10 modLfoToFilterFc
    { 0, -12000, 12000 },           // 11 modEnvToFilterFc
    { 0, -32768, 32767 },           // 12 endAddrsCoarseOffset
    { 0, -960, 960 },               // 13 modLfoToVolume
    { 0, 0, 0 },                    // 14 unused
    { 0, 0, 1000 },                 // 15 chorusEffectsSend
    { 0, 0, 1000 },                 // 16 reverbEffectsSend
    { 0, -500, 500 },               // 17 pan
    { 0, 0, 0 },                    // 18 unused
    { 0, 0, 0 },                    // 19 unused
    { 0, 0, 0 },                    // 20 unused
    { -12000, ZERO_TIME, 5000 },    // 21 delayModLFO
    { 0, -16000, 4500 },            // 22 freqModLFO
    { -12000, ZERO_TIME, 5000 },    // 23 delayVibLFO
    { 0, -16000, 4500 },            // 24 freqVibLFO
    { -12000, ZERO_TIME, 5000 },    // 25 delayModEnv
    { -12000, ZERO_TIME, 8000 },    // 26 attackModEnv
    { -12000, ZERO_TIME, 5000 },    // 27 holdModEnv
    { -12000, -12000, 8000 },       // 28 decayModEnv
    { 0, 0, 1000 },                 // 29 sustainModEnv
    { -12000, -12000, 8000 },       // 30 releaseModEnv
    { 0, -1200, 1200 },             // 31 keynumToModEnvHold
    { 0, -1200, 1200 },             // 32 keynumToModEnvDecay
    { -12000, ZERO_TIME, 5000 },    // 33 delayVolEnv
    { -12000, ZERO_TIME, 8000 },    // 34 attackVolEnv
    { -12000, ZERO_TIME, 5000 },    // 35 holdVolEnv
    { -12000, -12000, 8000 },       // 36 decayVolEnv
    { 0, 0, 960 },                  // 37 sustainVolEnv
    { -12000, -12000, 8000 },       // 38 releaseVolEnv
    { 0, -1200, 1200 },             // 39 keynumToVolEnvHold
    { 0, -1200, 1200 },             // 40 keynumToVolEnvDecay
    { 0, 0, 0 },                    // 41 instrument
    { 0, 0, 0 },                    // 42 reserved
    { 0, 0, 0 },                    // 43 keyRange
    { 0, 0, 0 },                    // 44 velRange
    { 0, -32768, 32767 },           // 45 startloopAddrsCoarseOffset
    { -1, -1, 127 },                // 46 keynum
    { -1, -1, 127 },                // 47 velocity
    { 0, 0, 1440 },                 // 48 initialAttenuation
    { 0, 0, 0 },                    // 49 reserved
    { 0, -32768, 32767 },           // 50 endloopAddrsCoarseOffset
    { 0, -120, 120 },               // 51 coarseTune
    { 0, -12700, 12700 },           // 52 fineTune
    { 0, 0, 0 },                    // 53 sampleID
    { 0, -32768, 32767 },           // 54 sampleModes: any other value than 1 to 4 is 0
    { 0, 0, 0 },                    // 55 reserved
    { 100, 0, 1200 },               // 56 scaleTuning
    { 0, 0, 32767 },                // 57 exclusiveClass
    { -1, -1, 127 },                // 58 overridingRootKey
    { 0, 0, 0 },                    // 59 unused
    { 0, 0, 0 },                    // 60 endOper
    { 0, 0, 4 },                    // 61 filterType
    { 13500, 1500, 13500 },         // 62 maxFilterFc
    { 0, -960, 960 },               // 63 filterQOffset
    { 0, -12000, 12000 },           // 64 vibLfoToFilterFc
    { 0, -960, 960 },               // 65 vibLfoToVolume
    { 0, -1000, 1000 },             // 66 modLfoToAmplitude
    { 0, -1000, 1000 },             // 67 vibLfoToAmplitude
    { ZERO_TIME, ZERO_TIME, 5000 }, // 68 fadeModLFO
    { ZERO_TIME, ZERO_TIME, 5000 }, // 69 fadeVibLFO
    { 0, 0, 3 },                    // 70 modLfoWaveform
    { 0, 0, 3 },                    // 71 vibLfoWaveform
    { 0, 0, 360 },                  // 72 modLfoStartPhase
    { 0, 0, 360 },                  // 73 vibLfoStartPhase
    { 0, -12000, 12000 },           // 74 modEnv2ToPitch
    { 0, -12000, 12000 },           // 75 modEnv2ToFilterFc
    { ZERO_TIME, ZERO_TIME, 5000 }, // 76 delayModEnv2
    { ZERO_TIME, ZERO_TIME, 8000 }, // 77 attackModEnv2
    { ZERO_TIME, ZERO_TIME, 5000 }, // 78 holdModEnv2
    { -12000, -12000, 8000 },       // 79 decayModEnv2
    { 0, 0, 1000 },                 // 80 sustainModEnv2
    { -12000, -12000, 8000 },       // 81 releaseModEnv2
    { 0, -1200, 1200 },             // 82 keynumToModEnv2Hold
    { 0, -1200, 1200 },             // 83 keynumToModEnv2Decay
    { -12000, -12000, 8000 },       // 84 decay2VolEnv
    { 0, -1440, 1440 },             // 85 sustain2VolEnv
    { 0, -1440, 1440 },             // 86 gain
    { ZERO_TIME, ZERO_TIME, 5000 }, // 87 delayVoice
    { 0, 0, 1 },                    // 88 ignoreNoteOff
    { 0, 0, 1000 }                  // 89 variationEffectsSend
};

static bool isEnumeration(int champ)
{
    return champ == champ_filterType || champ == champ_modLfoWaveform || champ == champ_vibLfoWaveform || champ == champ_ignoreNoteOff;
}

SfeParameters::SfeParameters()
{
    for (int i = 0; i < COUNT; i++)
    {
        _baseValues[i] = LIMITS[i].defaultValue;
        _offsets[i].store(0.0f, std::memory_order_relaxed);
        _modulations[i] = 0.0f;
        _values[i] = LIMITS[i].defaultValue;
    }
}

void SfeParameters::initialize(ISynthZone * instGlobalZone, ISynthZone * instZone, ISynthZone * prstGlobalZone, ISynthZone * prstZone)
{
    // A zone overrides its global zone, false if the generator is not set
    auto read = [](ISynthZone * globalZone, ISynthZone * zone, int champ, int16_t &value) {
        for (ISynthZone * current : { zone, globalZone })
        {
            if (current != nullptr && current->getAttributeSet()[champ])
            {
                value = current->getAttributeValues()[champ].shValue;
                if (champ == champ_initialAttenuation)
                    value = SfeRules::attenuationToSfe(value);
                return true;
            }
        }
        return false;
    };

    for (int i = 0; i < COUNT; i++)
    {
        int16_t instValue = LIMITS[i].defaultValue;
        int16_t prstValue = 0;
        if (SfeRules::isGenerator(i) && i != champ_keyRange && i != champ_velRange)
        {
            read(instGlobalZone, instZone, i, instValue);
            if (!SfeRules::isInstrumentOnly(i))
                read(prstGlobalZone, prstZone, i, prstValue);

            // The unknown values of an enumeration are the default one
            if (isEnumeration(i) && (instValue < LIMITS[i].min || instValue > LIMITS[i].max))
                instValue = LIMITS[i].defaultValue;
        }
        _baseValues[i] = static_cast<int16_t>(std::max(-32768, std::min(32767, static_cast<int>(instValue) + prstValue)));
    }
}

void SfeParameters::clearModulations()
{
    for (int i = 0; i < COUNT; i++)
        _modulations[i] = _offsets[i].load(std::memory_order_relaxed);
}

void SfeParameters::update()
{
    for (int i = 0; i < COUNT; i++)
    {
        float value = std::max(-32768.0f, std::min(32767.0f, static_cast<float>(_baseValues[i]) + _modulations[i]));
        value = std::max(static_cast<float>(LIMITS[i].min), std::min(static_cast<float>(LIMITS[i].max), value));
        _values[i] = isEnumeration(i) ? std::trunc(value) : value;
    }
}

float SfeParameters::getTime(AttributeType champ) const
{
    const float value = _values[champ];
    if (value <= ZERO_TIME)
        return 0.0f;
    return std::exp2(std::max(value, static_cast<float>(SHORTEST_TIME)) / 1200.0f);
}

float SfeParameters::getRealValue(AttributeType champ) const
{
    const float value = _values[champ];
    switch (champ)
    {
    case champ_delayModLFO: case champ_delayVibLFO: case champ_delayModEnv: case champ_attackModEnv: case champ_holdModEnv:
    case champ_decayModEnv: case champ_releaseModEnv: case champ_delayVolEnv: case champ_attackVolEnv: case champ_holdVolEnv:
    case champ_decayVolEnv: case champ_releaseVolEnv: case champ_fadeModLFO: case champ_fadeVibLFO: case champ_delayModEnv2:
    case champ_attackModEnv2: case champ_holdModEnv2: case champ_decayModEnv2: case champ_releaseModEnv2: case champ_decay2VolEnv:
    case champ_delayVoice:
        return getTime(champ);
    case champ_freqModLFO: case champ_freqVibLFO:
        return 8.176f * std::exp2(value / 1200.0f);
    case champ_initialFilterFc: case champ_maxFilterFc:
        return 440.0f * std::exp2((value - 6900.0f) / 1200.0f);
    case champ_initialFilterQ: case champ_filterQOffset: case champ_modLfoToVolume: case champ_vibLfoToVolume:
    case champ_sustainVolEnv: case champ_sustain2VolEnv: case champ_initialAttenuation: case champ_gain: // cB to dB
    case champ_chorusEffectsSend: case champ_reverbEffectsSend: case champ_variationEffectsSend: case champ_pan: // 0.1 % to %
    case champ_sustainModEnv: case champ_sustainModEnv2: case champ_modLfoToAmplitude: case champ_vibLfoToAmplitude:
        return 0.1f * value;
    default:
        return value;
    }
}
