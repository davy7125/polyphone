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

#include "voice.h"
#include "voicecontext.h"
#include "fastmaths.h"
#include "synthmath.h"
#include <utility>

alignas(32) float Voice::s_sinc_tables[8][RESAMPLING_SUBDIVISION][RESAMPLING_ORDER];
float Voice::s_floatConversionCoef24;

void Voice::prepareTables()
{
    // Create sinc tables with different windows (polyphase algorithm)
    // beta = 5   => Hamming window
    // beta = 6   => Hann window
    // beta = 8.6 => Blackman window
    for (int i = 0; i < 8; i++)
        SynthMath::fillSincTable(&s_sinc_tables[i][0][0], RESAMPLING_ORDER, RESAMPLING_SUBDIVISION, 4.3 + 0.5 * i);

    // Integer => float conversion
    s_floatConversionCoef24 = 1.0f / (0.5f + static_cast<float>(0x7FFFFF));
}

Voice::Voice(VoiceParam * voiceParam, ISynthListener * listener) :
    _listener(listener),
    _context(voiceParam->getContext()),
    _prstZone(nullptr),
    _instZone(nullptr),
    _smpl(nullptr),
    _dataSmpl16(nullptr),
    _dataSmpl24(nullptr),
    _voiceParam(voiceParam),
    _replacedData(nullptr)
{
    _pendingFrames.position = 0;
    _pendingFrames.length = 0;
    _glideOffset = _glideTarget = _glideStep = 0.0f;
    _crossfadeLength = _crossfadePosition = 0;
    _isCrossfadeIn = false;
    _startsAtLoop = false;

    // Array initialization
    _arrayLength = 0;
    _dataVolArray = nullptr;
    _dataModArray = nullptr;
    _modLfoArray = nullptr;
    _vibLfoArray = nullptr;
    reserve(DEFAULT_MAX_BLOCK_SIZE >> COMPUTATION_CHUNK_SHIFT);
}

Voice::~Voice()
{
    deleteArrays();
    deleteReplacedData(_replacedData.exchange(nullptr));
    if (_voiceParam->getType() != 0 && _dataSmpl16 != nullptr)
    {
        delete [] _dataSmpl24; // Possibly null (16-bit sample)
        delete [] _dataSmpl16;
        _dataSmpl16 = nullptr;
        _dataSmpl24 = nullptr;
    }
}

void Voice::deleteArrays()
{
    delete [] _dataVolArray;
    delete [] _dataModArray;
    delete [] _modLfoArray;
    delete [] _vibLfoArray;
}

void Voice::reserve(uint32_t chunkCount)
{
    if (chunkCount <= _arrayLength)
        return;

    deleteArrays();
    _arrayLength = chunkCount;
    _dataVolArray = new float[_arrayLength];
    _dataModArray = new float[_arrayLength];
    _modLfoArray = new float[_arrayLength];
    _vibLfoArray = new float[_arrayLength];
}

void Voice::initialize(int sf2Id, ISynthSoundfont * soundfont, ISynthInstPrst * prst, ISynthZone * prstZone, ISynthInstPrst * inst, ISynthZone * instZone,
                       ISynthSample * smpl, int8_t channel, int8_t key, int8_t vel, int8_t type, uint32_t audioSmplRate, int token,
                       int noteId)
{
    // Nothing computed yet
    _pendingFrames.position = 0;
    _pendingFrames.length = 0;

    // Possibly delete previous sample data that has been copied
    if (_voiceParam->getType() != 0 && _dataSmpl16 != nullptr)
    {
        delete [] _dataSmpl24; // Possibly null (16-bit sample)
        delete [] _dataSmpl16;
        _dataSmpl16 = nullptr;
        _dataSmpl24 = nullptr;
    }

    _voiceParam->initialize(sf2Id, soundfont, prst, prstZone, inst, instZone, smpl, channel, key, vel, type);
    deleteReplacedData(_replacedData.exchange(nullptr));
    _prstZone = prstZone;
    _instZone = instZone;
    _smpl = smpl;

    // The 8 least significant bits are missing for 16-bit samples (_dataSmpl24 is then null)
    smpl->getData(_dataSmplLength, _dataSmpl16, _dataSmpl24, _voiceParam->getType() != 0 /* copy data at the sample level */);
    _sincWindow = nullptr;

    _smplRate = smpl->getSampleRate();
    _smplPeak = smpl->getPeak();
    _smplScale = smpl->getScale();
    _sampleRootKey = smpl->getRootKey();
    _audioSmplRate = audioSmplRate;
    _audioSmplRateInv = 1.0f / _audioSmplRate;
    _gain = 0.0f;
    _token = token;
    _noteId = noteId;
    _loopMode = 0; // Read at the first computation
    _currentSmplPos = 0xFFFFFFFF;
    _elapsedSmplPos = 0;
    _time = 0;
    _release = false;
    _releaseRequest.store(0, std::memory_order_relaxed);
    _isFinished = false;
    _x1 = 0;
    _x2 = 0;
    _y1 = 0;
    _y2 = 0;
    _filterFrequency = -1.0f; // Coefficients not computed yet
    _filterInvQ = -1.0f;
    _isFilterOn = false;
    _volumeCoeff = 0;

    float sampleRateForChunks = static_cast<float>(_audioSmplRate) * static_cast<float>(COMPUTATION_CHUNK_INVERT);
    _modLFO.initialize(sampleRateForChunks);
    _vibLFO.initialize(sampleRateForChunks);
    _volEnvelope.initialize(sampleRateForChunks, false);
    _modEnvelope.initialize(sampleRateForChunks, true);

    // Durations in chunks for the stop of a voice (polyphony, processor)
    _computedChunks = 0;
    _youngChunkCount = static_cast<uint32_t>(YOUNG_VOICE_DURATION * sampleRateForChunks + 0.5f);
    _fadeOutLength = 0;
    _fadeOutPosition = 0;
    _fadeOutChunkCount = static_cast<uint32_t>(FADE_OUT_DURATION * sampleRateForChunks + 0.5f);
    if (_fadeOutChunkCount < 1)
        _fadeOutChunkCount = 1;

    // No legato
    _glideOffset = _glideTarget = _glideStep = 0.0f;
    _crossfadeLength = _crossfadePosition = 0;
    _isCrossfadeIn = false;
    _startsAtLoop = false;

    // Resampling initialization
    memset(_srcData16, 0, sizeof(_srcData16));
    memset(_srcData24, 0, sizeof(_srcData24));
    _lastDistanceFraction = 0;
    _moreAvailable = -1;

    if (_voiceParam->isSfe())
        initializeSfe();
}

bool Voice::generateData(float * data, uint32_t len)
{
    // Modulations changed by MIDI events
    _voiceParam->updateModulations();

    if (_voiceParam->isSfe())
        return generateSfeData(data, len);

    // Values read only once
    if (_currentSmplPos == 0xFFFFFFFF)
    {
        _currentSmplPos = _voiceParam->getPosition(champ_dwStart16);
        _loopMode = (char)_voiceParam->getInteger(champ_sampleModes);

        // Note continuing another one (legato): from the beginning of the loop, if any
        if (_startsAtLoop && (_loopMode == 1 || _loopMode == 3))
        {
            uint32_t loopStart = _voiceParam->getPosition(champ_dwStartLoop);
            if (loopStart > _currentSmplPos && loopStart < _voiceParam->getPosition(champ_dwEndLoop))
                _currentSmplPos = loopStart;
        }
    }

    // Data replaced by another thread (a load first: no write in the usual case)
    if (_replacedData.load(std::memory_order_acquire) != nullptr)
        applyReplacedData();

    // Release asked by another thread (a load first: no write in the usual case)
    if (_releaseRequest.load(std::memory_order_acquire) != 0)
    {
        int releaseRequest = _releaseRequest.exchange(0, std::memory_order_acquire);
        if (releaseRequest != 0)
            applyRelease(releaseRequest == 2);
    }

    int32_t playedNote = _voiceParam->getInteger(champ_keynum);
    float v_filterQ = _voiceParam->getFloat(champ_initialFilterQ);
    float v_filterFreq = _voiceParam->getFloat(champ_initialFilterFc);
    float v_modLfoToVolume = _voiceParam->getFloat(champ_modLfoToVolume);

    // Number of chunks (len is a multiple of COMPUTATION_CHUNK, the arrays have been reserved for it)
    uint32_t chunkCount = (len >> COMPUTATION_CHUNK_SHIFT);

    /// ENVELOPES ///
    float v_attenuation = _voiceParam->getFloat(champ_initialAttenuation);
    if (_volEnvelope.getEnvelope(_dataVolArray, chunkCount, _release, playedNote, FastMaths::fastPow10(0.05f * (_gain - v_attenuation - 0.5f * v_filterQ)), _voiceParam))
    {
        if (_loopMode != 3)
            _isFinished = true;
    }
    _modEnvelope.getEnvelope(_dataModArray, chunkCount, _release, playedNote, 1.0f, _voiceParam);

    // During the release, the voice ends after these chunks if it cannot be heard anymore: largest amplitude possible
    // under the noise floor, with the peak of the sample, the volume modulated by the LFO and the resonance of the
    // filter (Q dB, half of them being compensated by the gain of the envelope)
    if (_volEnvelope.isReleasing() && chunkCount > 0 &&
        _dataVolArray[chunkCount - 1] * _smplPeak *
        FastMaths::fastPow10(0.05f * SynthMath::abs(v_modLfoToVolume) + 0.025f * v_filterQ) < NOISE_FLOOR)
        _isFinished = true;

    /// LFOs ///
    _modLFO.getData(_modLfoArray, chunkCount,
                    _voiceParam->getFloat(champ_freqModLFO),
                    _voiceParam->getFloat(champ_delayModLFO));
    _vibLFO.getData(_vibLfoArray, chunkCount,
                    _voiceParam->getFloat(champ_freqVibLFO),
                    _voiceParam->getFloat(champ_delayVibLFO));

    bool isAudible = false;
    if (_dataSmpl16 == nullptr)
    {
        // Nothing to play
        finish();
    }
    else if (_loopMode == 2 && !_release)
    {
        // Blank until the release, nothing to fade
        if (_fadeOutLength > 0)
            _isFinished = true;
    }
    else
    {
        // LFOs and modulation effects
        int32_t v_modLfoToPitch = _voiceParam->getInteger(champ_modLfoToPitch);
        int32_t v_modLfoToFilterFreq = _voiceParam->getInteger(champ_modLfoToFilterFc);
        int32_t v_vibLfoToPitch = _voiceParam->getInteger(champ_vibLfoToPitch);
        int32_t v_modEnvToPitch = _voiceParam->getInteger(champ_modEnvToPitch);
        int32_t v_modEnvToFilterFc = _voiceParam->getInteger(champ_modEnvToFilterFc);

        // Pitch modulation
        int32_t v_rootkey = _voiceParam->getInteger(champ_overridingRootKey);
        int32_t v_scaleTune = _voiceParam->getInteger(champ_scaleTuning);
        int32_t v_fineTune = _voiceParam->getInteger(champ_fineTune);
        int32_t v_coarseTune = _voiceParam->getInteger(champ_coarseTune);
        float temperamentFineTune = _voiceParam->getKey() < 0 ? 0.0f : _context->getTemperamentFineTune(playedNote);
        float pitchShift = (playedNote - v_rootkey) * v_scaleTune + (temperamentFineTune + static_cast<float>(v_fineTune)) + 100.0f * v_coarseTune;
        float deltaPitchFixed = -1731.234f /* -1200 / ln(2) */ *
                                    std::log(static_cast<double>(_audioSmplRate) * 4400.f / (_smplRate * _context->getReferencePitch())) +
                                pitchShift;
        if (_sincWindow == nullptr)
            _sincWindow = s_sinc_tables[whichSincTable(_sampleRootKey, deltaPitchFixed)];

        // Exact ratio between the speed in the sample and the speed of the output, without the modulations
        double fixedRatio = static_cast<double>(_smplRate) * _context->getReferencePitch() /
                            (static_cast<double>(_audioSmplRate) * 4400.0) * std::exp2(pitchShift / 1200.0);

        // Loop
        uint32_t loopStart = _voiceParam->getPosition(champ_dwStartLoop);
        uint32_t loopEnd = _voiceParam->getPosition(champ_dwEndLoop);
        if (loopStart >= loopEnd && _loopMode != 2)
            _loopMode = 0;

        // Parameter for the low-pass filter
        // - 3.01f => so that a value of 0 gives a non-resonant low pass
        // If v_filterQ is 0, inv_q_lin is sqrt(2)
        float inv_q_lin = FastMaths::fastPow10(-0.05f * (v_filterQ - 3.01f));

        // In the loops below, the members are copied into local variables: the compiler could not keep them in
        // registers, since the data written might be one of them
        float (*sincWindow)[RESAMPLING_ORDER] = _sincWindow;

        bool wasFinished = _isFinished;
        for (uint32_t chunk = 0; chunk < chunkCount; ++chunk)
        {
            uint32_t sampleStart = (chunk << COMPUTATION_CHUNK_SHIFT);
            float * pDataEnd = &data[sampleStart + COMPUTATION_CHUNK];

            // End of the sample reached in the previous chunk: silent until the voice is removed, as if the chunks
            // were computed one by one (otherwise the filter would ring with the following ones)
            if (_isFinished && !wasFinished)
            {
                memset(&data[sampleStart], 0, (len - sampleStart) * sizeof(float));
                break;
            }

            // Distance between the points, fixed point with 32 bits for the fraction
            float pitchModulation = v_modEnvToPitch * _dataModArray[chunk] + v_modLfoToPitch * _modLfoArray[chunk] + v_vibLfoToPitch * _vibLfoArray[chunk];

            // Glide of a note played legato, the offset reaching its target
            if (_glideOffset != 0.0f || _glideTarget != 0.0f)
            {
                pitchModulation += getGlideCents(playedNote, v_scaleTune);
                if (_glideOffset < _glideTarget)
                    _glideOffset = _glideOffset + _glideStep < _glideTarget ? _glideOffset + _glideStep : _glideTarget;
                else if (_glideOffset > _glideTarget)
                    _glideOffset = _glideOffset - _glideStep > _glideTarget ? _glideOffset - _glideStep : _glideTarget;
            }
            double ratio = pitchModulation == 0.0f ? fixedRatio :
                               fixedRatio * FastMaths::fastPow2(pitchModulation * 0.000833333f /* 1:1200 */);

            // At most 16 octaves higher (an extreme scale tuning gives absurd ratios): the positions computed must stay
            // far from the limit of 2^31 frames per chunk, and the fixed point value must be valid
            if (!(ratio < MAX_PITCH_RATIO))
                ratio = MAX_PITCH_RATIO;
            uint64_t fixedGap = static_cast<uint64_t>(ratio * 4294967296.0 /* 2^32 */ + 0.5);

            // Resampling (sinc interpolation)
            if (_dataSmpl24 == nullptr)
                resample<false>(&data[sampleStart], pDataEnd, fixedGap, loopStart, loopEnd, sincWindow);
            else
                resample<true>(&data[sampleStart], pDataEnd, fixedGap, loopStart, loopEnd, sincWindow);

            // deltaCoeff is the linear evolution of the volume on a chunk
            // The target volume is based on:
            // * the volume envelope
            // * the volume modulation with values from the mod LFO converted to dB
            // The conversion from int16 to float is included here
            float targetCoeff = s_floatConversionCoef24 * _smplScale *
                                _dataVolArray[chunk] *
                                FastMaths::fastPow10(0.05f * v_modLfoToVolume * _modLfoArray[chunk]);

            applyFades(targetCoeff);
            float deltaCoeff = (targetCoeff - _volumeCoeff) * COMPUTATION_CHUNK_INVERT;

            // Silent chunk if the volume stays at 0 (delay of the envelope, end of the release)
            if (_volumeCoeff != 0.0f || deltaCoeff != 0.0f)
                isAudible = true;

            // Low-pass filter, its coefficients being computed again only if the frequency or the resonance changes
            float * pData = &data[sampleStart];
            float valTmp = v_filterFreq * FastMaths::fastPow2(
                         (v_modEnvToFilterFc * _dataModArray[chunk] + v_modLfoToFilterFreq * _modLfoArray[chunk]) * 0.000833333f /* 1:1200 */);
            if (valTmp != _filterFrequency || inv_q_lin != _filterInvQ)
            {
                _filterFrequency = valTmp;
                _filterInvQ = inv_q_lin;
                _isFilterOn = biQuadCoefficients(_filterCoeffs, valTmp, inv_q_lin);
            }
            float volumeCoeff = _volumeCoeff;
            if (_isFilterOn)
            {
                const float c0 = _filterCoeffs[0], c1 = _filterCoeffs[1], c2 = _filterCoeffs[2];
                float x1 = _x1, x2 = _x2, y1 = _y1, y2 = _y2, x;
                while (pData < pDataEnd)
                {
                    volumeCoeff += deltaCoeff;
                    x = *pData;
                    valTmp = c0 * (x + x1 + x1 + x2) + c1 * y1 + c2 * y2;
                    x2 = x1;
                    x1 = x;
                    y2 = y1;
                    y1 = valTmp;
                    (*pData++) = volumeCoeff * valTmp;
                }
                _x1 = x1;
                _x2 = x2;
                _y1 = y1;
                _y2 = y2;
            }
            else
            {
                if (deltaCoeff == 0)
                {
                    while (pData < pDataEnd)
                        (*pData++) *= volumeCoeff;
                }
                else
                {
                    while (pData < pDataEnd)
                    {
                        volumeCoeff += deltaCoeff;
                        (*pData++) *= volumeCoeff;
                    }
                }
            }
            _volumeCoeff = volumeCoeff;
        }
    }

    // Update the playback bar at the sample level
    if (_voiceParam->getKey() == -1 && _listener != nullptr)
    {
        if (_isFinished)
        {
            _listener->onSamplePositionChanged(0);
            _elapsedSmplPos = 0;
        }
        else
        {
            _elapsedSmplPos += len;
            if (_elapsedSmplPos > (_smplRate >> 5))
            {
                _listener->onSamplePositionChanged(_currentSmplPos);
                _elapsedSmplPos = 0;
            }
        }
    }

    _computedChunks += chunkCount;
    return isAudible;
}

void Voice::applyFades(float &coefficient)
{
    // Possibly a crossfade with another note (legato), equal power: a voice fading out is finished after its last chunk
    if (_crossfadeLength > 0)
    {
        if (_crossfadePosition < _crossfadeLength)
            _crossfadePosition++;
        float progress = 0.5f * static_cast<float>(_crossfadePosition) / static_cast<float>(_crossfadeLength);
        coefficient *= _isCrossfadeIn ? FastMaths::fastSin(progress) : FastMaths::fastCos(progress);
        if (_crossfadePosition >= _crossfadeLength)
        {
            if (_isCrossfadeIn)
                _crossfadeLength = 0;
            else
                _isFinished = true;
        }
    }

    // Possibly a linear fade until 0, the voice being finished after the last chunk of the fade
    if (_fadeOutLength > 0)
    {
        if (_fadeOutPosition < _fadeOutLength)
            _fadeOutPosition++;
        coefficient *= static_cast<float>(_fadeOutLength - _fadeOutPosition) / static_cast<float>(_fadeOutLength);
        if (_fadeOutPosition >= _fadeOutLength)
            _isFinished = true;
    }
}

template<bool IS_24_BITS>
void Voice::resample(float * pData, float * pDataEnd, uint64_t fixedGap, uint32_t loopStart, uint32_t loopEnd,
                     float (*sincWindow)[RESAMPLING_ORDER])
{
    int16_t * srcData16 = &_dataSmpl16[_currentSmplPos];
    uint8_t * srcData24 = IS_24_BITS ? &_dataSmpl24[_currentSmplPos] : nullptr;
    uint32_t nextPosition = 0;
    void(Voice::*slowExtractFunction)(uint32_t,uint32_t,uint32_t,int16_t*&,uint8_t*&) = 
        _voiceParam->isSfe() ? &Voice::getSfeData :
        ((_loopMode == 1 || (_loopMode == 3 && !_release)) ? &Voice::getDataWithLoop : &Voice::getData);

resample_fast:
    // Fast extraction, if possible
    {
        uint64_t distanceFraction = _lastDistanceFraction;
        int32_t moreAvailable = _moreAvailable;
        while (true)
        {
            distanceFraction += fixedGap;
            if ((int32_t)(nextPosition = static_cast<uint32_t>(distanceFraction >> 32)) > moreAvailable)
            {
                // Revert the last jump and update the current position
                distanceFraction -= fixedGap;
                _currentSmplPos += static_cast<uint32_t>(distanceFraction >> 32);
                _lastDistanceFraction = distanceFraction & 0xFFFFFFFF;
                goto resample_slow;
            }

            if constexpr (IS_24_BITS)
                (*pData++) = FastMaths::multiply8(sincWindow[(distanceFraction >> 24) & 0xFF], &srcData16[nextPosition], &srcData24[nextPosition]);
            else
                (*pData++) = FastMaths::multiply8(sincWindow[(distanceFraction >> 24) & 0xFF], &srcData16[nextPosition]);

            if (pData >= pDataEnd)
            {
                // Update the current position
                _currentSmplPos += nextPosition;
                _moreAvailable = moreAvailable - static_cast<int32_t>(nextPosition);
                _lastDistanceFraction = distanceFraction & 0xFFFFFFFF;
                return;
            }
        }
    }

resample_slow:
    // First data extraction or complex extraction (the members are modified by the extraction functions)
    while (true)
    {
        _lastDistanceFraction += fixedGap;
        (*this.*slowExtractFunction)(static_cast<uint32_t>(_lastDistanceFraction >> 32), loopStart, loopEnd, srcData16, srcData24);
        _lastDistanceFraction &= 0xFFFFFFFF;
        if constexpr (IS_24_BITS)
            (*pData++) = FastMaths::multiply8(sincWindow[(_lastDistanceFraction >> 24) & 0xFF], srcData16, srcData24);
        else
            (*pData++) = FastMaths::multiply8(sincWindow[(_lastDistanceFraction >> 24) & 0xFF], srcData16);

        if (pData >= pDataEnd)
            return;
        if (_moreAvailable > 0)
            goto resample_fast;
    }
}

// Used by voicesfe.cpp
template void Voice::resample<false>(float *, float *, uint64_t, uint32_t, uint32_t, float (*)[RESAMPLING_ORDER]);
template void Voice::resample<true>(float *, float *, uint64_t, uint32_t, uint32_t, float (*)[RESAMPLING_ORDER]);

void Voice::getData(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24)
{
    (void)loopStart;
    (void)loopEnd;

    // New sample position
    _currentSmplPos += goOn;

    // If at least RESAMPLING_ORDER points are available after the current position, use a pointer to the data directly
    if ((_moreAvailable = _dataSmplLength - _currentSmplPos - RESAMPLING_ORDER) >= 0)
    {
        srcData16 = &_dataSmpl16[_currentSmplPos];
        if (_dataSmpl24 != nullptr)
            srcData24 = &_dataSmpl24[_currentSmplPos];
        return;
    }

    int32_t remainingSamples = _dataSmplLength - _currentSmplPos;
    if (remainingSamples > 0)
    {
        // Copy what is possible to copy, fill the rest with 0
        memcpy(_srcData16, &_dataSmpl16[_currentSmplPos], remainingSamples * sizeof(int16_t));
        memset(&_srcData16[remainingSamples], 0, (RESAMPLING_ORDER - remainingSamples) * sizeof(int16_t));
        if (_dataSmpl24 != nullptr)
        {
            memcpy(_srcData24, &_dataSmpl24[_currentSmplPos], remainingSamples * sizeof(uint8_t));
            memset(&_srcData24[remainingSamples], 0, (RESAMPLING_ORDER - remainingSamples) * sizeof(uint8_t));
        }
    }
    else
    {
        // No more data, fill with 0
        memset(_srcData16, 0, RESAMPLING_ORDER * sizeof(int16_t));
        memset(_srcData24, 0, RESAMPLING_ORDER * sizeof(uint8_t));
    }

    finish();
    srcData16 = _srcData16;
    srcData24 = _srcData24;
}

void Voice::getDataWithLoop(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24)
{
    // New sample position
    _currentSmplPos += goOn;

    // Possibly go back to the beginning of the loop
    while (_currentSmplPos >= loopEnd)
        _currentSmplPos += loopStart - loopEnd;

    // If at least RESAMPLING_ORDER points are available after the current position, use a pointer to the data directly
    if ((_moreAvailable = loopEnd - _currentSmplPos - RESAMPLING_ORDER) >= 0)
    {
        srcData16 = &_dataSmpl16[_currentSmplPos];
        if (_dataSmpl24 != nullptr)
            srcData24 = &_dataSmpl24[_currentSmplPos];
        return;
    }

    if (loopEnd >= RESAMPLING_ORDER + loopStart)
    {
        // Or take the end + the beginning of the loop
        uint32_t remainingSamples = loopEnd - _currentSmplPos;
        memcpy(_srcData16, &_dataSmpl16[_currentSmplPos], remainingSamples * sizeof(int16_t));
        memcpy(&_srcData16[remainingSamples], &_dataSmpl16[loopStart], (RESAMPLING_ORDER - remainingSamples) * sizeof(int16_t));
        if (_dataSmpl24 != nullptr)
        {
            memcpy(_srcData24, &_dataSmpl24[_currentSmplPos], remainingSamples * sizeof(uint8_t));
            memcpy(&_srcData24[remainingSamples], &_dataSmpl24[loopStart], (RESAMPLING_ORDER - remainingSamples) * sizeof(uint8_t));
        }
    }
    else
    {
        // Or, if the loop is too short, use the loop several times
        uint32_t total = 0;
        while (total < RESAMPLING_ORDER)
        {
            const uint32_t chunk = SynthMath::min(loopEnd - _currentSmplPos, RESAMPLING_ORDER - total);
            memcpy(&_srcData16[total], &_dataSmpl16[_currentSmplPos], chunk * sizeof(int16_t));
            if (_dataSmpl24 != nullptr)
                memcpy(&_srcData24[total], &_dataSmpl24[_currentSmplPos], chunk * sizeof(uint8_t));
            _currentSmplPos += chunk;
            if (_currentSmplPos >= loopEnd)
                _currentSmplPos = loopStart;
            total += chunk;
        }
    }

    srcData16 = _srcData16;
    srcData24 = _srcData24;
}

void Voice::replaceData(int16_t * data16, uint8_t * data24, float peak)
{
    ReplacedData * replacedData = new ReplacedData();
    replacedData->data16 = data16;
    replacedData->data24 = data24;
    replacedData->peak = peak;

    // A replacement not applied yet is dropped
    deleteReplacedData(_replacedData.exchange(replacedData, std::memory_order_acq_rel));
}

void Voice::applyReplacedData()
{
    ReplacedData * replacedData = _replacedData.exchange(nullptr, std::memory_order_acq_rel);
    if (replacedData == nullptr)
        return;

    // Only the copies read by the voices playing a sample alone can be replaced
    if (_voiceParam->getType() != 0)
    {
        std::swap(_dataSmpl16, replacedData->data16);
        std::swap(_dataSmpl24, replacedData->data24);
        _smplPeak = replacedData->peak;
    }
    deleteReplacedData(replacedData); // Previous data
}

void Voice::deleteReplacedData(ReplacedData * replacedData)
{
    if (replacedData != nullptr)
    {
        delete [] replacedData->data16;
        delete [] replacedData->data24;
        delete replacedData;
    }
}

void Voice::release(bool quick)
{
    // A quick release replaces a release
    if (quick)
        _releaseRequest.store(2, std::memory_order_release);
    else
    {
        int expected = 0;
        if (!_releaseRequest.compare_exchange_strong(expected, 1, std::memory_order_release, std::memory_order_relaxed) && expected >= 3)
            _releaseRequest.compare_exchange_strong(expected, 1, std::memory_order_release, std::memory_order_relaxed);
    }
}

void Voice::noteOff()
{
    // Released in any case by both requests
    int expected = 0;
    if (!_releaseRequest.compare_exchange_strong(expected, _voiceParam->isSfe() ? 3 : 1, std::memory_order_release, std::memory_order_relaxed) &&
        expected == 4)
        _releaseRequest.compare_exchange_strong(expected, 1, std::memory_order_release, std::memory_order_relaxed);
}

void Voice::allNotesOff()
{
    int expected = 0;
    if (!_releaseRequest.compare_exchange_strong(expected, _voiceParam->isSfe() ? 4 : 1, std::memory_order_release, std::memory_order_relaxed) &&
        expected == 3)
        _releaseRequest.compare_exchange_strong(expected, 1, std::memory_order_release, std::memory_order_relaxed);
}

void Voice::applyRelease(bool quick)
{
    if (quick)
    {
        // Stopped by an exclusive class => quick release
        _volEnvelope.quickRelease();
    }
    else if (_loopMode == 2)
    {
        // Start of a sample in the release mode
        _volEnvelope.quickAttack();
    }
    _release = true;
}

void Voice::setGain(float gain)
{
    _gain = gain;
}

bool Voice::biQuadCoefficients(float * coeffs, float freq, float inv_Q)
{
    // Calcul des coefficients d'une structure bi-quad pour un passe-bas

    // The maximum frequency must be before the half the audio sample rate (otherwise resulting values can be > 1)
    // Range of theta is [0; 1] for [0; pi]
    float theta = 2.f * freq * _audioSmplRateInv;
    if (theta > 0.98f)
        theta = 0.98f;

    if (inv_Q <= 0.f)
        return false;

    float dTmp = inv_Q * FastMaths::fastSin(theta) * 0.5f;
    if (dTmp <= -1.0f)
        return false;

    float beta = 0.5f * (1.f - dTmp) / (1.f + dTmp);
    float gamma = (0.5f + beta) * FastMaths::fastCos(theta);
    coeffs[0] = (0.5f + beta - gamma) * 0.5f;
    coeffs[1] = 2.f * gamma;
    coeffs[2] = -2.f * beta;
    return true;
}


void Voice::changeKey(int8_t key, uint32_t glideChunks)
{
    // The pitch glides from the key heard to the new one (sinc window chosen again for its pitch)
    float heardKey = getHeardKey();
    _sincWindow = nullptr;
    _glideTarget = 0.0f;
    if (_voiceParam->setKey(key))
        setGlide(heardKey - static_cast<float>(key), glideChunks);
    else
        _glideOffset = 0.0f; // Pitch forced by a zone
}

void Voice::startLegato(float heardKey, float volumeLevel, float modLevel, uint32_t glideChunks, uint32_t fadeChunks)
{
    // The pitch glides from the key heard
    int8_t key = _voiceParam->getKey();
    _glideTarget = 0.0f;
    if (!_voiceParam->isKeyForced() && key >= 0)
        setGlide(heardKey - static_cast<float>(key), glideChunks);

    // No attack: envelopes from the levels of the note continued, fade-in from the beginning of the loop
    _volEnvelope.startFrom(volumeLevel);
    _modEnvelope.startFrom(modLevel);
    _sfe.volumeEnvelope.startFrom(volumeLevel);
    _sfe.modEnvelope.startFrom(modLevel);
    _crossfadeLength = fadeChunks > 0 ? fadeChunks : 1;
    _crossfadePosition = 0;
    _isCrossfadeIn = true;
    _startsAtLoop = true;
}

void Voice::crossfadeOut(int8_t key, uint32_t glideChunks, uint32_t fadeChunks)
{
    // The pitch glides to the new key, its own key being kept (without glide, the pitch does not change)
    int8_t ownKey = _voiceParam->getKey();
    if (glideChunks > 0 && !_voiceParam->isKeyForced() && ownKey >= 0)
    {
        _glideTarget = static_cast<float>(key - ownKey);
        setGlide(_glideOffset, glideChunks);
    }

    // Fade-out from the current level (a fade-in not finished being reversed)
    uint32_t length = fadeChunks > 0 ? fadeChunks : 1;
    uint32_t position = 0;
    if (_crossfadeLength > 0 && _isCrossfadeIn)
        position = length - SynthMath::min(length, _crossfadePosition * length / _crossfadeLength);
    _crossfadeLength = length;
    _crossfadePosition = position;
    _isCrossfadeIn = false;
}

void Voice::setGlide(float offset, uint32_t glideChunks)
{
    if (glideChunks == 0)
    {
        _glideOffset = _glideTarget;
        return;
    }
    _glideOffset = offset;
    _glideStep = (offset > _glideTarget ? offset - _glideTarget : _glideTarget - offset) / static_cast<float>(glideChunks);
}

float Voice::getGlideCents(int playedNote, int32_t scaleTuning)
{
    // Scale tuning for the keys, and the fine tunes of the temperament interpolated between the keys
    float cents = _glideOffset * static_cast<float>(scaleTuning);
    if (_voiceParam->getKey() >= 0)
    {
        float heardKey = static_cast<float>(playedNote) + _glideOffset;
        if (heardKey < 0.0f)
            heardKey = 0.0f;
        int lowKey = static_cast<int>(heardKey);
        float fraction = heardKey - static_cast<float>(lowKey);
        cents += (1.0f - fraction) * _context->getTemperamentFineTune(lowKey) +
                 fraction * _context->getTemperamentFineTune(lowKey + 1) - _context->getTemperamentFineTune(playedNote);
    }
    return cents;
}

void Voice::fadeOut()
{
    if (_fadeOutLength == 0)
    {
        _fadeOutLength = _fadeOutChunkCount;
        _fadeOutPosition = 0;
    }
}

void Voice::finish()
{
    // Notification for the sample player (voice -1)
    if (_voiceParam->getKey() == -1 && _listener != nullptr)
        _listener->onSampleReadFinished(_token);
    _isFinished = true;
}

int Voice::whichSincTable(unsigned char sampleRootKey, double shift)
{
    const double changeByRootKey = 0.03;
    const double changeByShift = 0.3;
    int index = static_cast<int>(3.0 + changeByRootKey * ((double)sampleRootKey - 64.) + changeByShift * shift + 0.5);
    if (index < 0)
        return 0;
    if (index > 7)
        return 7;
    return index;
}
