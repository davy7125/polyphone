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

#ifndef ENVELOPPEVOL_H
#define ENVELOPPEVOL_H

#include <cstdint>
class VoiceParam;

class EnveloppeVol
{
public:
    EnveloppeVol() {}

    void initialize(float chunkRate, bool isMod);

    // Apply an envelop on data
    // Return true if the end of the release is reached
    bool getEnvelope(float *data, uint32_t chunkCount, bool release, int note, float gain, VoiceParam * voiceParam);

    // Call a quick release
    void quickRelease();

    // Call a quick attack, just before the release (sample mode "release")
    void quickAttack();

    // Start without delay, attack and hold, the decay starting from a level (between 0 and 1): note continuing another
    // one played legato, which had this level
    void startFrom(float level);

    // Current level, between 0 and 1 (without the gain)
    float getLevel() const { return _lastValue; }

    // True during the release, while the envelope only decreases
    bool isReleasing() { return _currentPhase == phase6release; }

private:
    enum EnveloppePhase
    {
        phase1delay,
        phase2attack,
        phase3hold,
        phase4decay,
        phase5sustain,
        phase6quickAttack,
        phase6release,
        phase7off
    };

    // State of the system
    uint32_t _currentChunk;
    float _lastValue;
    EnveloppePhase _currentPhase;

    float _chunkRate;
    bool _isMod;
    bool _quickRelease;
    float _quickAttackTarget;

    // Durations (in chunks) and coefficients for a version of the parameters and a note
    void updateParameters(uint32_t version, int note, VoiceParam * voiceParam);

    // Decay of the volume envelope until the sustain level, return the next chunk
    uint32_t applyDecay(float * data, uint32_t chunk, uint32_t chunkCount, float gain);

    uint32_t _parameterVersion;
    int _parameterNote;
    uint32_t _timeDelay, _timeAttack, _timeHold, _timeDecay, _timeRelease, _timeQuick;
    float _levelSustain;
    float _attackCoef, _decayCoef, _releaseCoef, _releaseCoefQuick;
};

#endif // ENVELOPPEVOL_H
