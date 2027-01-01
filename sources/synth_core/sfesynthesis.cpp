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

#include "sfesynthesis.h"
#include <algorithm>
#include <cmath>

static const double PI = 3.14159265358979323846;

// Attenuation in centibels to an amplitude
static float toAmplitude(float attenuation)
{
    return std::pow(10.0f, -0.005f * attenuation);
}

/// LFO

void SfeLfo::initialize(float phase)
{
    _time = 0.0f;
    _phase = phase - std::floor(phase);
}

void SfeLfo::advance(float delay, float frequency)
{
    // The phase only moves after the delay
    const float active = std::min(1.0f, _time + 1.0f - delay);
    _time += 1.0f;
    if (active > 0.0f)
    {
        _phase += static_cast<double>(frequency) * active;
        _phase -= std::floor(_phase);
    }
}

float SfeLfo::getValue(int waveform, float delay, float fade) const
{
    const float time = _time - delay;
    if (time < 0.0f)
        return 0.0f;

    const float p = static_cast<float>(_phase);
    float value;
    switch (waveform)
    {
    case WAVEFORM_SAWTOOTH:
        value = p < 0.5f ? 2.0f * p : 2.0f * p - 2.0f;
        break;
    case WAVEFORM_SINE:
        value = static_cast<float>(std::sin(2.0 * PI * _phase));
        break;
    case WAVEFORM_SQUARE:
        value = p < 0.5f ? 1.0f : -1.0f;
        break;
    default:
        value = p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
        break;
    }
    return time < fade ? value * time / fade : value;
}

/// Volume envelope

void SfeVolumeEnvelope::initialize()
{
    _phase = PHASE_DELAY;
    _time = 0.0f;
    _amplitude = 0.0f;
    _attenuation = 0.0f;
    _quickDuration = 0.0f;
}

float SfeVolumeEnvelope::getLevel() const
{
    switch (_phase)
    {
    case PHASE_DELAY: case PHASE_OFF:
        return 0.0f;
    case PHASE_ATTACK:
        return _amplitude;
    case PHASE_HOLD:
        return 1.0f;
    default:
        return toAmplitude(_attenuation);
    }
}

float SfeVolumeEnvelope::getStartLevel(const Parameters &parameters) const
{
    if (_phase != PHASE_DELAY)
        return getLevel();
    return parameters.delay <= 0.0f && parameters.attack <= 0.0f ? 1.0f : 0.0f;
}

bool SfeVolumeEnvelope::moveTo(float target, float duration, float &remaining)
{
    const float distance = target - _attenuation;
    const float needed = std::fabs(distance) * duration / SILENCE;
    if (needed > remaining)
    {
        _attenuation += distance * remaining / needed;
        remaining = 0.0f;
        return true;
    }
    _attenuation = target;
    remaining -= needed;
    return false;
}

void SfeVolumeEnvelope::advance(const Parameters &parameters)
{
    float remaining = 1.0f;
    for (;;)
    {
        switch (_phase)
        {
        case PHASE_DELAY: case PHASE_ATTACK: case PHASE_HOLD: {
            const float duration = _phase == PHASE_DELAY ? parameters.delay : (_phase == PHASE_ATTACK ? parameters.attack : parameters.hold);
            if (duration - _time > remaining)
            {
                _time += remaining;
                if (_phase == PHASE_ATTACK)
                    _amplitude = _time / duration;
                return;
            }
            remaining -= std::max(0.0f, duration - _time);
            _time = 0.0f;
            _phase = _phase == PHASE_DELAY ? PHASE_ATTACK : (_phase == PHASE_ATTACK ? PHASE_HOLD : PHASE_DECAY);
            _amplitude = _phase == PHASE_ATTACK ? 0.0f : 1.0f;
            break;
        }
        case PHASE_DECAY:
            if (moveTo(parameters.sustain, parameters.decay, remaining))
                return;
            _phase = parameters.sustain2 != parameters.sustain ? PHASE_DECAY2 : PHASE_SUSTAIN;
            break;
        case PHASE_DECAY2:
            if (moveTo(parameters.sustain2, parameters.decay2, remaining))
                return;
            _phase = PHASE_SUSTAIN;
            break;
        case PHASE_SUSTAIN:
            _attenuation = parameters.sustain2;
            if (_attenuation >= SILENCE)
                _phase = PHASE_OFF;
            return;
        case PHASE_RELEASE:
            if (moveTo(SILENCE, _quickDuration > 0.0f ? _quickDuration : parameters.release, remaining))
                return;
            _phase = PHASE_OFF;
            return;
        case PHASE_OFF:
            return;
        }
    }
}

void SfeVolumeEnvelope::release(const Parameters &parameters)
{
    if (_phase == PHASE_RELEASE || _phase == PHASE_OFF)
        return;

    // From the current level
    const float level = getStartLevel(parameters);
    _attenuation = level > 0.0f ? std::min(SILENCE, -200.0f * std::log10(level)) : SILENCE;
    _phase = PHASE_RELEASE;
}

void SfeVolumeEnvelope::quickRelease(const Parameters &parameters, float duration)
{
    release(parameters);
    _quickDuration = duration;
}

void SfeVolumeEnvelope::startFrom(float level)
{
    _phase = PHASE_DECAY;
    _attenuation = level > 0.0f ? std::max(0.0f, std::min(SILENCE, -200.0f * std::log10(level))) : SILENCE;
}

/// Modulation envelope

void SfeModulationEnvelope::initialize(const Parameters &parameters)
{
    _phase = PHASE_DELAY;
    _time = 0.0f;
    _level = 0.0f;
    run(parameters, 0.0f); // Level at the beginning, if some durations are 0
}

void SfeModulationEnvelope::advance(const Parameters &parameters)
{
    run(parameters, 1.0f);
}

void SfeModulationEnvelope::run(const Parameters &parameters, float remaining)
{
    for (;;)
    {
        switch (_phase)
        {
        case PHASE_DELAY: case PHASE_ATTACK: case PHASE_HOLD: {
            const float duration = _phase == PHASE_DELAY ? parameters.delay : (_phase == PHASE_ATTACK ? parameters.attack : parameters.hold);
            if (duration - _time > remaining)
            {
                _time += remaining;
                if (_phase == PHASE_ATTACK)
                {
                    // Convex curve
                    const float progress = _time / duration;
                    _level = progress <= 0.0f ? 0.0f : std::max(0.0f, 1.0f + 5.0f / 12.0f * std::log10(progress));
                }
                return;
            }
            remaining -= std::max(0.0f, duration - _time);
            _time = 0.0f;
            _phase = _phase == PHASE_DELAY ? PHASE_ATTACK : (_phase == PHASE_ATTACK ? PHASE_HOLD : PHASE_DECAY);
            _level = _phase == PHASE_ATTACK ? 0.0f : 1.0f;
            break;
        }
        case PHASE_DECAY: {
            const float needed = std::fabs(_level - parameters.sustain) * parameters.decay;
            if (needed > remaining)
            {
                _level += (parameters.sustain - _level) * remaining / needed;
                return;
            }
            remaining -= needed;
            _phase = PHASE_SUSTAIN;
            break;
        }
        case PHASE_SUSTAIN:
            _level = parameters.sustain;
            return;
        case PHASE_RELEASE:
            _level = parameters.release > 0.0f ? std::max(0.0f, _level - remaining / parameters.release) : 0.0f;
            return;
        }
    }
}

void SfeModulationEnvelope::release()
{
    _phase = PHASE_RELEASE;
}

void SfeModulationEnvelope::startFrom(float level)
{
    _phase = PHASE_DECAY;
    _level = std::max(0.0f, std::min(1.0f, level));
}

/// Filter

void SfeFilter::initialize()
{
    _type = -1; // Coefficients not computed
    _cutoff = _resonance = 0.0f;
    _isNeutral = true;
    _b0 = _b1 = _b2 = _a1 = _a2 = 0.0;
    _z1 = _z2 = 0.0;
}

void SfeFilter::configure(int type, float cutoff, float resonance, float sampleRate)
{
    if (type == _type && cutoff == _cutoff && resonance == _resonance)
        return;
    _type = type;
    _cutoff = cutoff;
    _resonance = resonance;

    // Only an open lowpass without resonance changes nothing
    _isNeutral = (type == TYPE_LOWPASS && cutoff >= 13500.0f && resonance == 0.0f);
    if (_isNeutral)
        return;

    // Bilinear transform, k being the cutoff with its prewarping. The very low cutoffs are limited (1 mHz): the values would
    // not be precise enough.
    double frequency = 440.0 * std::exp2((static_cast<double>(cutoff) - 6900.0) / 1200.0);
    frequency = std::max(0.001, std::min(0.45 * sampleRate, frequency));
    const double k = std::tan(PI * frequency / sampleRate);
    const double k2 = k * k;
    const double inverseQ = std::pow(10.0, -(static_cast<double>(resonance) - 30.1) / 200.0);
    const double norm = 1.0 / (1.0 + k * inverseQ + k2);
    _a1 = 2.0 * (k2 - 1.0) * norm;
    _a2 = (1.0 - k * inverseQ + k2) * norm;
    switch (type)
    {
    case TYPE_HIGHPASS:
        _b0 = norm;
        _b1 = -2.0 * norm;
        _b2 = norm;
        break;
    case TYPE_BANDPASS:
        _b0 = k * norm;
        _b1 = 0.0;
        _b2 = -k * norm;
        break;
    case TYPE_PEAK:
        _b0 = (k2 - 1.0) * norm;
        _b1 = 2.0 * (k2 + 1.0) * norm;
        _b2 = _b0;
        break;
    case TYPE_NOTCH:
        _b0 = (k2 + 1.0) * norm;
        _b1 = 2.0 * (k2 - 1.0) * norm;
        _b2 = _b0;
        break;
    default:
        _b0 = k2 * norm;
        _b1 = 2.0 * _b0;
        _b2 = _b0;
        break;
    }
}

void SfeFilter::process(float * data, uint32_t length, float level, float delta)
{
    if (_isNeutral)
    {
        for (uint32_t i = 0; i < length; i++)
        {
            level += delta;
            data[i] *= level;
        }
        _z1 = _z2 = 0.0;
        return;
    }

    const double b0 = _b0, b1 = _b1, b2 = _b2, a1 = _a1, a2 = _a2;
    double z1 = _z1, z2 = _z2;
    for (uint32_t i = 0; i < length; i++)
    {
        const double x = data[i];
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        level += delta;
        data[i] = static_cast<float>(y) * level;
    }
    _z1 = z1;
    _z2 = z2;
}
