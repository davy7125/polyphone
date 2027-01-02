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

#ifndef SFESYNTHESIS_H
#define SFESYNTHESIS_H

#include <cstdint>

// Elements of the voices playing the SFe soundfonts (specification of SFe 4.0 section 8), computed once per chunk. The times
// are in chunks, with fractions.

// LFO with a waveform, a start phase, a delay and a fade
class SfeLfo
{
public:
    enum Waveform
    {
        WAVEFORM_TRIANGLE = 0,
        WAVEFORM_SAWTOOTH = 1,
        WAVEFORM_SINE = 2,
        WAVEFORM_SQUARE = 3
    };

    // Phase from 0 to 1
    void initialize(float phase);

    // Go to the next chunk, the frequency being in cycles per chunk
    void advance(float delay, float frequency);

    // Value from -1 to 1 at the current time
    float getValue(int waveform, float delay, float fade) const;

private:
    float _time;
    double _phase;
};

// Volume envelope: attack linear in amplitude, other phases linear in centibels
class SfeVolumeEnvelope
{
public:
    static constexpr float SILENCE = 960.0f; // cB

    struct Parameters
    {
        float delay, attack, hold, decay, decay2, release; // The decays and the release are the times for 960 cB
        float sustain;  // cB
        float sustain2; // End level of the second decay, cB
    };

    void initialize();
    void advance(const Parameters &parameters);
    void release(const Parameters &parameters);
    void quickRelease(const Parameters &parameters, float duration);

    // No delay, attack and hold, the decay starting from a level (legato)
    void startFrom(float level);

    // Amplitude from 0 to 1. At the beginning it is 1 if the delay and the attack are 0.
    float getLevel() const;
    float getStartLevel(const Parameters &parameters) const;
    bool isReleasing() const { return _phase == PHASE_RELEASE; }
    bool isFinished() const { return _phase == PHASE_OFF; }

private:
    enum Phase
    {
        PHASE_DELAY,
        PHASE_ATTACK,
        PHASE_HOLD,
        PHASE_DECAY,
        PHASE_DECAY2,
        PHASE_SUSTAIN,
        PHASE_RELEASE,
        PHASE_OFF
    };

    // Move the attenuation toward a target, false if it is reached before the end of the remaining time
    bool moveTo(float target, float duration, float &remaining);

    Phase _phase;
    float _time;          // In the phase
    float _amplitude;     // During the attack
    float _attenuation;   // After it, cB
    float _quickDuration; // 0 if there is no quick release
};

// Modulation envelope: convex attack, other phases linear
class SfeModulationEnvelope
{
public:
    struct Parameters
    {
        float delay, attack, hold, decay, release; // The decay and the release are the times for the whole range
        float sustain; // From 0 to 1
    };

    void initialize(const Parameters &parameters);
    void advance(const Parameters &parameters);
    void release();
    void startFrom(float level);
    float getLevel() const { return _level; } // From 0 to 1

private:
    enum Phase
    {
        PHASE_DELAY,
        PHASE_ATTACK,
        PHASE_HOLD,
        PHASE_DECAY,
        PHASE_SUSTAIN,
        PHASE_RELEASE
    };

    void run(const Parameters &parameters, float remaining);

    Phase _phase;
    float _time;
    float _level;
};

// Second order filter
class SfeFilter
{
public:
    enum Type
    {
        TYPE_LOWPASS = 0,
        TYPE_HIGHPASS = 1,
        TYPE_BANDPASS = 2,
        TYPE_PEAK = 3,
        TYPE_NOTCH = 4
    };

    void initialize();

    // Cutoff in absolute cents, before its limit (0.45 * sample rate), and resonance in cB. The coefficients are computed again
    // only if something changes.
    void configure(int type, float cutoff, float resonance, float sampleRate);

    // Filter a chunk, its level going from a coefficient to another
    void process(float * data, uint32_t length, float level, float delta);

private:
    int _type;
    float _cutoff, _resonance;
    bool _isNeutral;
    double _b0, _b1, _b2, _a1, _a2;
    double _z1, _z2; // State (transposed direct form II)
};

// State of a voice
struct SfeVoiceState
{
    SfeLfo modLfo, vibLfo;
    SfeVolumeEnvelope volumeEnvelope;
    SfeModulationEnvelope modEnvelope, modEnvelope2;
    SfeFilter filter;

    // Values read when the voice starts
    uint32_t delayChunks; // Chunks before the beginning of the voice
    uint32_t start, end, loopStart, loopEnd;
    bool hasStarted;
    bool isReleasedBeforeStart;
    float scaleTuning; // Cents per key

    // Values for a version of the parameters
    uint32_t parameterVersion;
    SfeVolumeEnvelope::Parameters volumeParameters;
    SfeModulationEnvelope::Parameters modParameters, modParameters2;
    float modLfoDelay, modLfoFade, modLfoFrequency;
    float vibLfoDelay, vibLfoFade, vibLfoFrequency;
};

#endif // SFESYNTHESIS_H
