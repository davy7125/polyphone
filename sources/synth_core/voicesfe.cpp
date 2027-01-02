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

// Computation of the voices of an SFe soundfont (class Voice): the rules are the ones of the specification of SFe 4.0 section 8

#include "voice.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "fastmaths.h"
#include "sferules.h"
#include "synthmath.h"
#include "voicecontext.h"

// Release of a voice stopped by its exclusive class, in seconds for 96 dB
static const float QUICK_RELEASE_DURATION = 0.04f;

// Centibels to a factor
static float toFactor(float centibels)
{
    return std::pow(10.0f, 0.005f * centibels);
}

void Voice::initializeSfe()
{
    const SfeParameters &parameters = _voiceParam->getSfeParameters();
    const float chunkRate = static_cast<float>(_audioSmplRate) * static_cast<float>(COMPUTATION_CHUNK_INVERT);

    // Values read once, at the note-on
    _sfe.delayChunks = static_cast<uint32_t>(parameters.getTime(champ_delayVoice) * chunkRate + 0.5f);
    _sfe.hasStarted = false;
    _sfe.isReleasedBeforeStart = false;
    _sfe.scaleTuning = parameters.get(champ_scaleTuning);
    _sfe.modLfo.initialize(parameters.get(champ_modLfoStartPhase) / 360.0f);
    _sfe.vibLfo.initialize(parameters.get(champ_vibLfoStartPhase) / 360.0f);

    _sfe.parameterVersion = 0; // The versions start at 1
    updateSfeParameters();
    _sfe.volumeEnvelope.initialize();
    _sfe.modEnvelope.initialize(_sfe.modParameters);
    _sfe.modEnvelope2.initialize(_sfe.modParameters2);
    _sfe.filter.initialize();

    // Points of the sample, limited to its data
    _sfe.start = std::min(_voiceParam->getPosition(champ_dwStart16), _dataSmplLength > 0 ? _dataSmplLength - 1 : 0);
    _sfe.end = std::min(_voiceParam->getPosition(champ_dwLength), _dataSmplLength);
    _sfe.loopStart = std::min(_voiceParam->getPosition(champ_dwStartLoop), _dataSmplLength);
    _sfe.loopEnd = std::min(_voiceParam->getPosition(champ_dwEndLoop), _dataSmplLength);
    if (_sfe.loopEnd < _sfe.loopStart)
        std::swap(_sfe.loopStart, _sfe.loopEnd);
    _currentSmplPos = _sfe.start;

    // Loop mode: 0 (none), 1 (forward), 2 (start on release), 3 (forward until the release) or 4 (alternating)
    const int loopMode = parameters.getInteger(champ_sampleModes);
    _loopMode = static_cast<char>(loopMode >= 1 && loopMode <= 4 ? loopMode : 0);
    if (_loopMode != 2 && _sfe.loopStart == _sfe.loopEnd)
        _loopMode = 0;
    else if (_loopMode == 4 && _sfe.loopEnd - _sfe.loopStart == 1)
        _loopMode = 1;
}

void Voice::updateSfeParameters()
{
    const uint32_t version = _voiceParam->getVersion();
    if (version == _sfe.parameterVersion)
        return;
    _sfe.parameterVersion = version;

    // Durations in chunks
    const SfeParameters &parameters = _voiceParam->getSfeParameters();
    const float chunkRate = static_cast<float>(_audioSmplRate) * static_cast<float>(COMPUTATION_CHUNK_INVERT);
    const float keyDistance = static_cast<float>(60 - _voiceParam->getInteger(champ_keynum));
    auto getDuration = [&](AttributeType champ) { return parameters.getTime(champ) * chunkRate; };
    auto getKeyFactor = [&](AttributeType champ) { return std::exp2(parameters.get(champ) * keyDistance / 1200.0f); };

    SfeVolumeEnvelope::Parameters &volume = _sfe.volumeParameters;
    const float decayFactor = getKeyFactor(champ_keynumToVolEnvDecay);
    volume.delay = getDuration(champ_delayVolEnv);
    volume.attack = getDuration(champ_attackVolEnv);
    volume.hold = getDuration(champ_holdVolEnv) * getKeyFactor(champ_keynumToVolEnvHold);
    volume.decay = getDuration(champ_decayVolEnv) * decayFactor;
    volume.decay2 = getDuration(champ_decay2VolEnv) * decayFactor;
    volume.release = getDuration(champ_releaseVolEnv);
    volume.sustain = parameters.get(champ_sustainVolEnv);
    volume.sustain2 = std::max(0.0f, std::min(SfeVolumeEnvelope::SILENCE, volume.sustain + parameters.get(champ_sustain2VolEnv)));

    SfeModulationEnvelope::Parameters &mod = _sfe.modParameters;
    mod.delay = getDuration(champ_delayModEnv);
    mod.attack = getDuration(champ_attackModEnv);
    mod.hold = getDuration(champ_holdModEnv) * getKeyFactor(champ_keynumToModEnvHold);
    mod.decay = getDuration(champ_decayModEnv) * getKeyFactor(champ_keynumToModEnvDecay);
    mod.release = getDuration(champ_releaseModEnv);
    mod.sustain = 1.0f - 0.001f * parameters.get(champ_sustainModEnv);

    SfeModulationEnvelope::Parameters &mod2 = _sfe.modParameters2;
    mod2.delay = getDuration(champ_delayModEnv2);
    mod2.attack = getDuration(champ_attackModEnv2);
    mod2.hold = getDuration(champ_holdModEnv2) * getKeyFactor(champ_keynumToModEnv2Hold);
    mod2.decay = getDuration(champ_decayModEnv2) * getKeyFactor(champ_keynumToModEnv2Decay);
    mod2.release = getDuration(champ_releaseModEnv2);
    mod2.sustain = 1.0f - 0.001f * parameters.get(champ_sustainModEnv2);

    _sfe.modLfoDelay = getDuration(champ_delayModLFO);
    _sfe.modLfoFade = getDuration(champ_fadeModLFO);
    _sfe.modLfoFrequency = parameters.getRealValue(champ_freqModLFO) / chunkRate;
    _sfe.vibLfoDelay = getDuration(champ_delayVibLFO);
    _sfe.vibLfoFade = getDuration(champ_fadeVibLFO);
    _sfe.vibLfoFrequency = parameters.getRealValue(champ_freqVibLFO) / chunkRate;
}

void Voice::applySfeRelease(bool quick)
{
    const float chunkRate = static_cast<float>(_audioSmplRate) * static_cast<float>(COMPUTATION_CHUNK_INVERT);
    if (quick)
        _sfe.volumeEnvelope.quickRelease(_sfe.volumeParameters, QUICK_RELEASE_DURATION * chunkRate);
    else
        _sfe.volumeEnvelope.release(_sfe.volumeParameters);
    _sfe.modEnvelope.release();
    _sfe.modEnvelope2.release();
    if (quick && _loopMode == 2 && !_release)
        _isFinished = true; // The sample has not started
    _release = true;
}

bool Voice::generateSfeData(float * data, uint32_t len)
{
    updateSfeParameters();
    const SfeParameters &parameters = _voiceParam->getSfeParameters();

    // Note continuing another one (legato): from the beginning of the loop, if any
    if (_startsAtLoop)
    {
        _startsAtLoop = false;
        if ((_loopMode == 1 || _loopMode == 3 || _loopMode == 4) && _sfe.loopStart > _currentSmplPos)
            _currentSmplPos = _sfe.loopStart;
    }

    // Release asked by another thread (a load first: no write in the usual case)
    if (_releaseRequest.load(std::memory_order_acquire) != 0)
    {
        const int request = _releaseRequest.exchange(0, std::memory_order_acquire);
        const bool quick = (request == 2);
        const bool isNoteOffIgnored = parameters.getInteger(champ_ignoreNoteOff) == 1;
        if (request == 4 && !isNoteOffIgnored)
        {
            // All notes off: the key is released separately, possibly later (pedal)
        }
        else if (request == 3 && isNoteOffIgnored)
        {
            // Note-off ignored: a sample starting on the release never starts
            if (_loopMode == 2)
                _isFinished = true;
        }
        else if (_sfe.hasStarted)
            applySfeRelease(quick);
        else if (quick)
            _isFinished = true; // Never heard
        else
            _sfe.isReleasedBeforeStart = true;
    }

    if (_dataSmpl16 == nullptr)
        finish(); // Nothing to play
    if (_isFinished)
        return false;

    // Pitch without the modulations of the envelopes and of the LFOs
    const int32_t playedNote = _voiceParam->getInteger(champ_keynum);
    const float temperamentFineTune = _voiceParam->getKey() < 0 ? 0.0f : _context->getTemperamentFineTune(playedNote);
    const float pitchShift = static_cast<float>(playedNote - _voiceParam->getInteger(champ_overridingRootKey)) * _sfe.scaleTuning +
                             temperamentFineTune + static_cast<float>(_voiceParam->getSampleFineTune()) +
                             parameters.get(champ_fineTune) + 100.0f * parameters.get(champ_coarseTune);
    const double tuningRatio = static_cast<double>(_smplRate) * _context->getReferencePitch() / (static_cast<double>(_audioSmplRate) * 4400.0);
    if (_sincWindow == nullptr)
        _sincWindow = s_sinc_tables[whichSincTable(_sampleRootKey, 1200.0 * std::log2(tuningRatio) + pitchShift)];

    // Level without the envelope and the LFOs: the attenuation and the gain are limited separately, the resonance lowering the
    // level by half of its value
    const float filterQ = parameters.get(champ_initialFilterQ);
    const float levelFactor = s_floatConversionCoef24 * _smplScale * FastMaths::fastPow10(0.05f * _gain) *
                              toFactor(parameters.get(champ_gain) - parameters.get(champ_initialAttenuation) - 0.5f * filterQ);
    const float modLfoToVolume = parameters.get(champ_modLfoToVolume), vibLfoToVolume = parameters.get(champ_vibLfoToVolume);
    const float modLfoToAmplitude = 0.001f * parameters.get(champ_modLfoToAmplitude);
    const float vibLfoToAmplitude = 0.001f * parameters.get(champ_vibLfoToAmplitude);
    auto getLevel = [&](float envelope, float modLfo, float vibLfo) {
        float level = levelFactor * envelope;
        if (modLfoToVolume != 0.0f || vibLfoToVolume != 0.0f)
            level *= toFactor(modLfoToVolume * modLfo + vibLfoToVolume * vibLfo);
        if (modLfoToAmplitude != 0.0f || vibLfoToAmplitude != 0.0f)
            level *= std::max(0.0f, std::min(2.0f, 1.0f + modLfoToAmplitude * modLfo + vibLfoToAmplitude * vibLfo));
        return level;
    };

    const float modLfoToPitch = parameters.get(champ_modLfoToPitch), vibLfoToPitch = parameters.get(champ_vibLfoToPitch);
    const float modEnvToPitch = parameters.get(champ_modEnvToPitch), modEnv2ToPitch = parameters.get(champ_modEnv2ToPitch);
    const float modLfoToFilter = parameters.get(champ_modLfoToFilterFc), vibLfoToFilter = parameters.get(champ_vibLfoToFilterFc);
    const float modEnvToFilter = parameters.get(champ_modEnvToFilterFc), modEnv2ToFilter = parameters.get(champ_modEnv2ToFilterFc);
    const float initialCutoff = parameters.get(champ_initialFilterFc), maxCutoff = parameters.get(champ_maxFilterFc);
    const float resonance = filterQ + parameters.get(champ_filterQOffset);
    const int filterType = parameters.getInteger(champ_filterType);
    const int modWaveform = parameters.getInteger(champ_modLfoWaveform), vibWaveform = parameters.getInteger(champ_vibLfoWaveform);

    bool isAudible = false;
    const uint32_t chunkCount = (len >> COMPUTATION_CHUNK_SHIFT);
    for (uint32_t chunk = 0; chunk < chunkCount; ++chunk)
    {
        float * chunkData = &data[chunk << COMPUTATION_CHUNK_SHIFT];
        if (_isFinished)
        {
            // Silent until the voice is removed
            memset(chunkData, 0, (chunkCount - chunk) * COMPUTATION_CHUNK * sizeof(float));
            break;
        }

        // Delay of the whole voice
        if (_sfe.delayChunks > 0)
        {
            _sfe.delayChunks--;
            memset(chunkData, 0, COMPUTATION_CHUNK * sizeof(float));
            if (_fadeOutLength > 0)
                _isFinished = true;
            continue;
        }

        // Evolution of the envelopes and of the LFOs, from the beginning to the end of the chunk
        const float modLfoStart = _sfe.modLfo.getValue(modWaveform, _sfe.modLfoDelay, _sfe.modLfoFade);
        const float vibLfoStart = _sfe.vibLfo.getValue(vibWaveform, _sfe.vibLfoDelay, _sfe.vibLfoFade);
        const float modEnvStart = _sfe.modEnvelope.getLevel(), modEnv2Start = _sfe.modEnvelope2.getLevel();
        const bool isStarting = !_sfe.hasStarted;
        if (isStarting)
        {
            // Without delay and attack, the voice starts at its peak
            _sfe.hasStarted = true;
            if (_crossfadeLength == 0)
                _volumeCoeff = getLevel(_sfe.volumeEnvelope.getStartLevel(_sfe.volumeParameters), modLfoStart, vibLfoStart);
        }
        _sfe.volumeEnvelope.advance(_sfe.volumeParameters);
        _sfe.modEnvelope.advance(_sfe.modParameters);
        _sfe.modEnvelope2.advance(_sfe.modParameters2);
        _sfe.modLfo.advance(_sfe.modLfoDelay, _sfe.modLfoFrequency);
        _sfe.vibLfo.advance(_sfe.vibLfoDelay, _sfe.vibLfoFrequency);
        const float modLfoEnd = _sfe.modLfo.getValue(modWaveform, _sfe.modLfoDelay, _sfe.modLfoFade);
        const float vibLfoEnd = _sfe.vibLfo.getValue(vibWaveform, _sfe.vibLfoDelay, _sfe.vibLfoFade);
        const float modLfo = 0.5f * (modLfoStart + modLfoEnd), vibLfo = 0.5f * (vibLfoStart + vibLfoEnd);
        const float modEnv = 0.5f * (modEnvStart + _sfe.modEnvelope.getLevel());
        const float modEnv2 = 0.5f * (modEnv2Start + _sfe.modEnvelope2.getLevel());

        // Note released before the beginning of the voice, or during its first chunk: it is heard, then released
        if (isStarting && _sfe.isReleasedBeforeStart)
            applySfeRelease(false);
        if (_sfe.volumeEnvelope.isFinished())
            _isFinished = true;

        if (_loopMode == 2 && !_release)
        {
            // Silent until the release
            memset(chunkData, 0, COMPUTATION_CHUNK * sizeof(float));
            _volumeCoeff = getLevel(_sfe.volumeEnvelope.getLevel(), modLfoEnd, vibLfoEnd); // For the beginning of the sample
            if (_fadeOutLength > 0)
                _isFinished = true;
            continue;
        }

        // Resampling
        float pitch = pitchShift + modEnvToPitch * modEnv + modEnv2ToPitch * modEnv2 + modLfoToPitch * modLfo + vibLfoToPitch * vibLfo;
        if (_glideOffset != 0.0f || _glideTarget != 0.0f)
        {
            // Glide of a note played legato, the offset reaching its target
            pitch += getGlideCents(playedNote, SynthMath::round32(_sfe.scaleTuning));
            if (_glideOffset < _glideTarget)
                _glideOffset = std::min(_glideTarget, _glideOffset + _glideStep);
            else if (_glideOffset > _glideTarget)
                _glideOffset = std::max(_glideTarget, _glideOffset - _glideStep);
        }
        double ratio = tuningRatio * std::exp2(static_cast<double>(pitch) / 1200.0);
        if (!(ratio < MAX_PITCH_RATIO))
            ratio = MAX_PITCH_RATIO;
        const uint64_t fixedGap = static_cast<uint64_t>(ratio * 4294967296.0 /* 2^32 */ + 0.5);
        if (_dataSmpl24 == nullptr)
            resample<false>(chunkData, chunkData + COMPUTATION_CHUNK, fixedGap, _sfe.loopStart, _sfe.loopEnd, _sincWindow);
        else
            resample<true>(chunkData, chunkData + COMPUTATION_CHUNK, fixedGap, _sfe.loopStart, _sfe.loopEnd, _sincWindow);

        // Filter, and level going to its value at the end of the chunk
        float target = getLevel(_sfe.volumeEnvelope.getLevel(), modLfoEnd, vibLfoEnd);
        applyFades(target);
        float cutoff = initialCutoff + modEnvToFilter * modEnv + modEnv2ToFilter * modEnv2 + modLfoToFilter * modLfo + vibLfoToFilter * vibLfo;
        if (maxCutoff < 13500.0f)
            cutoff = std::min(cutoff, maxCutoff);
        _sfe.filter.configure(filterType, cutoff, resonance, static_cast<float>(_audioSmplRate));
        _sfe.filter.process(chunkData, COMPUTATION_CHUNK, _volumeCoeff, (target - _volumeCoeff) * static_cast<float>(COMPUTATION_CHUNK_INVERT));
        if (_volumeCoeff != 0.0f || target != 0.0f)
            isAudible = true;
        _volumeCoeff = target;
    }

    _computedChunks += chunkCount;
    return isAudible;
}

void Voice::getSfeData(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24)
{
    _currentSmplPos += goOn;

    // Number of points that can be read directly from the current position
    const uint32_t loopLength = loopEnd - loopStart;
    const bool isLooping = _loopMode == 1 || _loopMode == 4 || (_loopMode == 3 && !_release);
    const bool isAlternating = (_loopMode == 4);
    const uint32_t roundTrip = isAlternating ? 2 * (loopLength - 1) : loopLength;
    int64_t available;
    if (isLooping)
    {
        // Possibly go back in the loop. With an alternating loop, the position goes on after the end for the way back.
        if (_currentSmplPos >= loopEnd)
            _currentSmplPos = loopStart + (_currentSmplPos - loopStart) % roundTrip;
        available = static_cast<int64_t>(loopEnd) - _currentSmplPos;
    }
    else
        available = static_cast<int64_t>(_sfe.end) - _currentSmplPos;

    _moreAvailable = static_cast<int32_t>(std::min<int64_t>(available - RESAMPLING_ORDER, INT32_MAX));
    if (available >= RESAMPLING_ORDER)
    {
        srcData16 = &_dataSmpl16[_currentSmplPos];
        if (_dataSmpl24 != nullptr)
            srcData24 = &_dataSmpl24[_currentSmplPos];
        return;
    }

    // Points that the position reaches next: in the loop, or nothing after the end
    for (uint32_t i = 0; i < RESAMPLING_ORDER; i++)
    {
        uint32_t position = _currentSmplPos + i;
        bool isInside = true;
        if (!isLooping)
            isInside = position < _sfe.end;
        else if (position >= loopEnd)
        {
            position = (position - loopStart) % roundTrip;
            position = loopStart + (position < loopLength ? position : roundTrip - position);
        }
        _srcData16[i] = isInside ? _dataSmpl16[position] : 0;
        if (_dataSmpl24 != nullptr)
            _srcData24[i] = isInside ? _dataSmpl24[position] : 0;
    }
    if (!isLooping)
        finish();
    srcData16 = _srcData16;
    srcData24 = _srcData24;
}
