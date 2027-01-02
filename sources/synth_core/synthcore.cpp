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

#include "synthcore.h"
#include <cstring>
#include <thread>
#include <chrono>
#include <mutex>
#include "modulatordata.h"
#include "voice.h"
#include "fastmaths.h"
#include "synthmath.h"

// Value of an attribute in a zone, 0 if it is not set
static AttributeValue getAttribute(ISynthZone * zone, AttributeType champ)
{
    if (zone->getAttributeSet()[champ])
        return zone->getAttributeValues()[champ];

    AttributeValue value;
    value.wValue = 0;
    return value;
}

// Key or velocity range of a zone, defaultRange if it is not set
static RangesType getRange(ISynthZone * zone, AttributeType champ, RangesType defaultRange)
{
    return zone->getAttributeSet()[champ] ? zone->getAttributeValues()[champ].rValue : defaultRange;
}

// Lock shared with the audio thread, which only tries to take it
static bool tryLock(std::atomic<int> &lock)
{
    int expected = 0;
    return lock.compare_exchange_strong(expected, 1, std::memory_order_acquire);
}

static void unlock(std::atomic<int> &lock)
{
    lock.store(0, std::memory_order_release);
}

SynthCore::SynthCore(ISynthSoundfonts * soundfonts, ISynthListener * listener) :
    _soundfonts(soundfonts),
    _sampleRate(44100),
    _smplGain(0),
    _smplIsStereoEnabled(false),
    _smplIsLoopEnabled(true),
    _isClipping(true),
    _sampleVoiceTokenCounter(0),
    _noteId(0),
    _outputL(nullptr),
    _outputR(nullptr),
    _outputPosition(0),
    _outputAvailable(0),
    _effectPosition(0),
    _effectConfigurationChanged(false),
    _effectConfigurationLock(0)
{
    for (int i = 0; i < MAX_CHANNEL + 2; i++)
        _channelGains[i] = 0;
    _voices.initialize(listener, &_context);
    setMaxBlockSize(DEFAULT_MAX_BLOCK_SIZE);
}

SynthCore::~SynthCore()
{
    FastMaths::deleteAlignedBuffer(_outputL);
    FastMaths::deleteAlignedBuffer(_outputR);
}

void SynthCore::setMaxBlockSize(uint32_t maxBlockSize, bool withChannelOutputs)
{
    uint32_t previousCapacity = _buses.capacity();
    _buses.reserve(maxBlockSize, withChannelOutputs);
    if (_buses.capacity() == previousCapacity)
        return;

    _voices.reserve(_buses.capacity() >> COMPUTATION_CHUNK_SHIFT);

    // The frames not returned yet are lost
    FastMaths::deleteAlignedBuffer(_outputL);
    FastMaths::deleteAlignedBuffer(_outputR);
    _outputL = FastMaths::newAlignedBuffer(_buses.capacity());
    _outputR = FastMaths::newAlignedBuffer(_buses.capacity());
    _outputPosition = 0;
    _outputAvailable = 0;
}

void SynthCore::setMaxPolyphony(int maxPolyphony)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    _voices.setMaxPolyphony(maxPolyphony);
}

void SynthCore::setRealTime(bool isRealTime)
{
    _voices.setRealTime(isRealTime);
}

void SynthCore::prepareTables()
{
    // Synths can be created by several threads at the same time
    static std::once_flag once;
    std::call_once(once, []() {
        SFModulator::prepareConversionTables();
        FastMaths::initialize();
        Voice::prepareTables();
    });
}

int SynthCore::playSample(int sf2Id, int sampleIndex, int channel, int key, int velocity)
{
    // Keys not used by the temperament (scale) are not played
    if (key >= 0 && !_context.isKeyUsed(key))
        return -1;

    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    _noteId++; // Shared by all voices started here

    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(sf2Id);
    if (soundfont == nullptr)
        return -1;
    ISynthSample * smpl = soundfont->getSynthSample(sampleIndex);
    if (smpl == nullptr)
        return -1;
    int playingToken = playSmpl(sf2Id, smpl, channel, key, velocity, false);

    // Stereo link?
    if (smpl->getSampleType() != monoSample && smpl->getSampleType() != RomMonoSample)
    {
        ISynthSample * otherSmpl = soundfont->getSynthSample(smpl->getLinkedSampleIndex());
        if (otherSmpl != nullptr)
            playSmpl(sf2Id, otherSmpl, channel, key, velocity, true);
    }

    // Prepared voices are now ready to be computed
    _voices.addPreparedVoices();

    return playingToken;
}

void SynthCore::playInstrument(int sf2Id, int instrumentIndex, int channel, int key, int velocity)
{
    // Keys not used by the temperament (scale) are not played
    if (key >= 0 && !_context.isKeyUsed(key))
        return;

    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    _noteId++; // Shared by all voices started here

    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(sf2Id);
    if (soundfont == nullptr)
        return;

    // Launch the instrument and all other instruments that are "always played"
    for (int i = 0; i < soundfont->getInstrumentCount(); ++i)
    {
        ISynthInstPrst * inst = soundfont->getInstrumentAt(i);
        if (inst->isAlwaysPlayed() || inst->getIndex() == instrumentIndex)
            playInst(sf2Id, soundfont, inst, channel, key, velocity);
    }

    // Prepared voices are now ready to be computed
    _voices.addPreparedVoices();
}

void SynthCore::playPreset(int sf2Id, int presetIndex, int channel, int key, int velocity)
{
    // Keys not used by the temperament (scale) are not played
    if (key >= 0 && !_context.isKeyUsed(key))
        return;

    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    _noteId++; // Shared by all voices started here

    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(sf2Id);
    if (soundfont == nullptr)
        return;

    // Launch the preset and all other presets that are "always played"
    for (int i = 0; i < soundfont->getPresetCount(); ++i)
    {
        ISynthInstPrst * prst = soundfont->getPresetAt(i);
        if (prst->isAlwaysPlayed() || prst->getIndex() == presetIndex)
            playPrst(sf2Id, soundfont, prst, channel, key, velocity);
    }

    // Prepared voices are now ready to be computed
    _voices.addPreparedVoices();
}

void SynthCore::playPresetLegato(int sf2Id, int presetIndex, int channel, int previousKey, int key, int velocity,
                                 float glideSeconds)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    // Voices of the previous key that are still held (not released, not fading out)
    auto isPrevious = [sf2Id, channel, previousKey](Voice * voice) {
        VoiceParam * voiceParam = voice->getParam();
        return voiceParam->getChannel() == channel && voiceParam->getSf2Id() == sf2Id &&
               voiceParam->getKey() == previousKey && voiceParam->getType() == 0 && !voice->isInRelease() &&
               !voice->isFinished() && !voice->isFadingOut();
    };
    _legato.voiceCount = 0;
    Voice * reference = nullptr; // Loudest one
    float heardKey = static_cast<float>(previousKey);
    bool isHeardKeyKnown = false;
    for (int i = 0; i < count1 + count2; ++i)
    {
        Voice * voice = i < count1 ? voices1[i] : voices2[i - count1];
        if (!isPrevious(voice))
            continue;
        if (_legato.voiceCount < MAX_LEGATO_VOICES)
            _legato.voices[_legato.voiceCount++] = voice;
        if (reference == nullptr || voice->getVolumeLevel() > reference->getVolumeLevel())
            reference = voice;
        if (!isHeardKeyKnown && !voice->getParam()->isKeyForced())
        {
            // Pitch of the note, possibly during a glide
            heardKey = voice->getHeardKey();
            isHeardKeyKnown = true;
        }
    }
    if (reference == nullptr)
    {
        // Nothing to continue
        playPreset(sf2Id, presetIndex, channel, key, velocity);
        return;
    }

    // The previous voices fade out if the new key is not played (scale)
    uint32_t glideChunks = static_cast<uint32_t>(glideSeconds * static_cast<float>(_sampleRate) * COMPUTATION_CHUNK_INVERT + 0.5f);
    uint32_t fadeChunks = static_cast<uint32_t>(LEGATO_CROSSFADE_DURATION * static_cast<float>(_sampleRate) * COMPUTATION_CHUNK_INVERT + 0.5f);
    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(sf2Id);
    if (soundfont != nullptr && (key < 0 || _context.isKeyUsed(key)))
    {
        // New voices with the note id of the previous ones (one note: no exclusive class between them, kept or stopped
        // together), and the voices continuing with the new key (playSmpl)
        int noteId = _noteId;
        _noteId = reference->getNoteId();
        _legato.isActive = true;
        _legato.heardKey = heardKey;
        _legato.volumeLevel = reference->getVolumeLevel();
        _legato.modLevel = reference->getModLevel();
        _legato.glideChunks = glideChunks;
        _legato.fadeChunks = fadeChunks;
        for (int i = 0; i < soundfont->getPresetCount(); ++i)
        {
            ISynthInstPrst * prst = soundfont->getPresetAt(i);
            if (prst->isAlwaysPlayed() || prst->getIndex() == presetIndex)
                playPrst(sf2Id, soundfont, prst, channel, key, velocity);
        }
        _legato.isActive = false;
        _noteId = noteId;
    }

    // The other previous voices fade out, their pitch also gliding
    _voices.getVoices(voices1, count1, voices2, count2);
    for (int i = 0; i < count1 + count2; ++i)
    {
        Voice * voice = i < count1 ? voices1[i] : voices2[i - count1];
        if (isPrevious(voice))
            voice->crossfadeOut(static_cast<int8_t>(key), glideChunks, fadeChunks);
    }

    // Prepared voices are now ready to be computed
    _voices.addPreparedVoices();
}

void SynthCore::playPrst(int sf2Id, ISynthSoundfont * soundfont, ISynthInstPrst * prst, int channel, int key, int velocity)
{
    // Default preset ranges
    RangesType fullRange;
    fullRange.byLo = 0;
    fullRange.byHi = 127;
    RangesType defaultKeyRange = getRange(prst->getGlobalZone(), champ_keyRange, fullRange);
    RangesType defaultVelRange = getRange(prst->getGlobalZone(), champ_velRange, fullRange);

    // Browse the ranges of all linked instruments
    RangesType currentKeyRange, currentVelRange;
    for (int i = 0; i < prst->getZoneCount(); ++i)
    {
        // Skip hidden or muted zones
        ISynthZone * prstZone = prst->getZone(i);
        if (!prstZone->isPlayable())
            continue;

        // Check that {key, vel} is in the zone and go inside the instruments
        currentKeyRange = getRange(prstZone, champ_keyRange, defaultKeyRange);
        currentVelRange = getRange(prstZone, champ_velRange, defaultVelRange);
        if (currentKeyRange.byLo <= key && key <= currentKeyRange.byHi && currentVelRange.byLo <= velocity && velocity <= currentVelRange.byHi)
        {
            ISynthInstPrst * inst = soundfont->getSynthInstrument(getAttribute(prstZone, champ_instrument).dwValue);
            if (inst != nullptr)
                this->playInst(sf2Id, soundfont, inst, channel, key, velocity, prst, prstZone);
        }
    }
}

void SynthCore::playInst(int sf2Id, ISynthSoundfont * soundfont, ISynthInstPrst * inst, int channel, int key, int velocity,
                         ISynthInstPrst * prst, ISynthZone * prstZone)
{
    // Default instrument ranges
    RangesType fullRange;
    fullRange.byLo = 0;
    fullRange.byHi = 127;
    RangesType defaultKeyRange = getRange(inst->getGlobalZone(), champ_keyRange, fullRange);
    RangesType defaultVelRange = getRange(inst->getGlobalZone(), champ_velRange, fullRange);

    // Browse the range of all linked samples
    RangesType currentKeyRange, currentVelRange;
    for (int i = 0; i < inst->getZoneCount(); ++i)
    {
        // Skip hidden or muted zones
        ISynthZone * instZone = inst->getZone(i);
        if (!instZone->isPlayable())
            continue;

        // Check that {key, vel} is in the zone and go inside the samples
        currentKeyRange = getRange(instZone, champ_keyRange, defaultKeyRange);
        currentVelRange = getRange(instZone, champ_velRange, defaultVelRange);
        if (currentKeyRange.byLo <= key && key <= currentKeyRange.byHi && currentVelRange.byLo <= velocity && velocity <= currentVelRange.byHi)
        {
            ISynthSample * smpl = soundfont->getSynthSample(getAttribute(instZone, champ_sampleID).dwValue);
            if (smpl != nullptr)
                this->playSmpl(sf2Id, smpl, channel, key, velocity, false,
                               inst, instZone, prst, prstZone, soundfont);
        }
    }
}

int SynthCore::playSmpl(int sf2Id, ISynthSample * smpl, int channel, int key, int velocity, bool other,
                        ISynthInstPrst * inst, ISynthZone * instZone,
                        ISynthInstPrst * prst, ISynthZone * prstZone, ISynthSoundfont * soundfont)
{
    // Legato: a voice of the previous key playing the same zones continues with this key
    if (_legato.isActive && instZone != nullptr)
    {
        for (int i = 0; i < _legato.voiceCount; i++)
        {
            Voice * previous = _legato.voices[i];
            if (previous != nullptr && previous->getInstZone() == instZone && previous->getPrstZone() == prstZone &&
                previous->getSample() == smpl)
            {
                previous->changeKey(static_cast<int8_t>(key), _legato.glideChunks);
                _legato.voices[i] = nullptr;
                return -1;
            }
        }
    }

    // Load the sound: not played if its data is not available yet (no voice taken)
    if (!smpl->loadData())
        return -1;

    int currentToken = _sampleVoiceTokenCounter.fetch_add(1, std::memory_order_relaxed);

    // Get a new voice to prepare
    Voice * voice = _voices.getVoiceToPrepare();
    if (voice == nullptr) // Maybe nothing else can be added
        return currentToken;

    // Configure it
    voice->initialize(sf2Id, soundfont, prst, prstZone, inst, instZone, smpl,
                      channel, key, velocity, inst == nullptr ? (other ? 2 : 1) : 0,
                      _sampleRate, currentToken, _noteId);
    configureVoice(voice);

    // Possibly another data for a sample played alone (or for all voices)
    for (const ReplacedSample &replacement : _replacedSamples)
        if (replacement.sf2Id == sf2Id && replacement.smpl == smpl && (inst == nullptr || replacement.allVoices))
            replaceVoiceData(voice, smpl, &replacement);

    // Legato: continuation of the previous note
    if (_legato.isActive && inst != nullptr)
        voice->startLegato(_legato.heardKey, _legato.volumeLevel, _legato.modLevel, _legato.glideChunks,
                           _legato.fadeChunks);

    return currentToken;
}

void SynthCore::configureVoice(Voice * voice)
{
    // Loop / gain
    VoiceParam * voiceParam = voice->getParam();
    if (voiceParam->getType() == 0)
    {
        // Sample triggered from the instrument or preset level
        int channel = voiceParam->getChannel();
        float channelGain = (channel >= -1 && channel <= MAX_CHANNEL) ? _channelGains[channel + 1] : 0;
        voice->setGain(_configuration.masterGain + channelGain);
    }
    else
    {
        // Sample triggered from the sample level
        voiceParam->setLoopMode(_smplIsLoopEnabled ? 1 : 0);

        float pan = voiceParam->getCurrentFloat(champ_pan); // Possibly not the audio thread
        if (_smplIsStereoEnabled)
        {
            if (pan < 0)
                voiceParam->setPan(-50.0f);
            else if (pan > 0.0f)
                voiceParam->setPan(50.0f);

            voice->setGain(_configuration.masterGain + _smplGain);
        }
        else
        {
            if (pan < 0.0f)
                voiceParam->setPan(-1.0f);
            else if (pan > 0.0f)
                voiceParam->setPan(1.0f);

            voice->setGain(voiceParam->getType() == 1 ? _configuration.masterGain + _smplGain : -1000.0f);
        }
    }
}

void SynthCore::configureVoices()
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    Voice * voice;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voice = i < count1 ? voices1[i] : voices2[i - count1];
        configureVoice(voice);
    }
}

void SynthCore::releaseVoices(int sf2Id, int presetId, int channel, int key, bool fast, bool isNoteOff, bool isAllNotesOff)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    Voice * voice;
    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voice = i < count1 ? voices1[i] : voices2[i - count1];
        voiceParam = voice->getParam();

        // Channel filter
        if (channel != -2 && voiceParam->getChannel() != channel)
            continue;

        // Sf2 filter
        if (sf2Id != -1 && voiceParam->getSf2Id() != sf2Id)
            continue;

        // Preset filter
        if (presetId != -1 && voiceParam->getPresetId() != -1 && voiceParam->getPresetId() != presetId)
            continue;

        // Key filter
        if (key != -2 && (key != -1 || voiceParam->getKey() >= 0) && voiceParam->getKey() != key)
            continue;

        if (isNoteOff)
            voice->noteOff();
        else if (isAllNotesOff)
            voice->allNotesOff();
        else
            voice->release(fast);
    }
}

void SynthCore::stop(bool allChannels, bool fast)
{
    // Stop required for all voices
    releaseVoices(-1, -1, allChannels ? -2 : -1, -2, fast);
}

bool SynthCore::hasVoices(int sf2Id)
{
    // The finished voices are removed from the list before the next computation, the others are possibly computed
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);
    for (int i = 0; i < count1 + count2; ++i)
        if ((i < count1 ? voices1[i] : voices2[i - count1])->getParam()->getSf2Id() == sf2Id)
            return true;
    return false;
}

void SynthCore::setChannelGain(int channel, float gain)
{
    if (channel < -1 || channel > MAX_CHANNEL)
        return;

    {
        std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
        if (_channelGains[channel + 1] == gain)
            return;
        _channelGains[channel + 1] = gain;
    }

    // The voices playing reach the new gain progressively (linear evolution of the volume on each chunk)
    configureVoices();
}

void SynthCore::configure(const SynthCoreConfig &configuration)
{
    // The notes go on
    bool gainChanged;
    {
        std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
        gainChanged = (configuration.masterGain != _configuration.masterGain);
        _configuration = configuration;
    }

    // Reverb and chorus, updated by the audio thread before computing its next chunks so that it never stops them
    while (!tryLock(_effectConfigurationLock))
        std::this_thread::yield();
    _effectConfiguration = configuration;
    _effectConfigurationChanged.store(true, std::memory_order_relaxed);
    unlock(_effectConfigurationLock);

    // Share of the duration of the audio that computing the voices can take in real time
    _voices.setCpuBudget(configuration.cpuBudget);

    // Settings read by the voices
    _context.setTuning(configuration.referencePitch, configuration.temperament, configuration.temperamentUsed,
                       configuration.temperamentRelativeKey, configuration.temperamentReferenceKey);
    _context.setModulatorVelToFilterType(configuration.modulatorVelToFilterType);

    // The voices playing reach the new gain progressively (linear evolution of the volume on each chunk)
    if (gainChanged)
        configureVoices();

    // The voices playing follow the global envelope (durations and sustain level read again by their envelopes)
    if (_context.setEnvelope(configuration.envelopeChanges, configuration.envelopeValues))
    {
        std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
        Voice ** voices1, ** voices2;
        int count1, count2;
        _voices.getVoices(voices1, count1, voices2, count2);
        for (int i = 0; i < count1 + count2; ++i)
            (i < count1 ? voices1[i] : voices2[i - count1])->getParam()->processContextChanged();
    }
}

void SynthCore::updateEffects(const SynthCoreConfig &configuration)
{
    _reverb.setTargetMix(0.01 * configuration.revLevel);
    _reverb.setRoomSize(0.01 * configuration.revSize);
    _reverb.setWidth(0.01 * configuration.revWidth);
    _reverb.setDamping(0.01 * configuration.revDamping);

    SynthChorus * choruses[2] = { &_chorusRev, &_chorus };
    for (SynthChorus * chorus : choruses)
    {
        chorus->setTargetMix(0.005 * configuration.choLevel);
        chorus->setTargetModDepth(0.00025 * configuration.choDepth);
        chorus->setModFrequency(0.06667 * configuration.choFrequency);
    }
}

void SynthCore::setMidiValues(IMidiValues * midiValues)
{
    _context.setMidiValues(midiValues);
}

void SynthCore::setSampleRate(uint32_t sampleRate)
{
    // Mutex not mandatory: no data generation when the sample rate changes
    _sampleRate = sampleRate;

    // Reset, the frames computed with the previous sample rate are not returned
    this->stop(true, true);
    _outputAvailable = 0;
    _voices.setSampleRate(sampleRate);
    _reverb.setSampleRate(sampleRate);
    _chorusRev.setSampleRate(sampleRate);
    _chorus.setSampleRate(sampleRate);
}

void SynthCore::setSampleGain(double gain)
{
    // Modification du gain des samples
    _smplGain = gain;
    configureVoices();
}

void SynthCore::setStereo(bool isStereoEnabled)
{
    // Enable the stereo when playing a sample
    _smplIsStereoEnabled = isStereoEnabled;
    configureVoices();
}

void SynthCore::setLoopEnabled(bool isEnabled)
{
    // Enable the loop when playing a sample
    _smplIsLoopEnabled = isEnabled;
    configureVoices();
}

void SynthCore::setStartLoop(uint32_t startLoop, bool withLinkedSample)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getType() == 1 || (voiceParam->getType() == 2 && withLinkedSample))
            voiceParam->setLoopStart(startLoop);
    }
}

void SynthCore::setEndLoop(uint32_t endLoop, bool withLinkedSample)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getType() == 1 || (voiceParam->getType() == 2 && withLinkedSample))
            voiceParam->setLoopEnd(endLoop);
    }
}

void SynthCore::setPitchCorrection(int16_t correction, bool withLinkedSample)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getType() == 1 || (voiceParam->getType() == 2 && withLinkedSample))
            voiceParam->setFineTune(correction);
    }
}

void SynthCore::setSampleData(int sf2Id, int sampleIndex, const int16_t * data16, const uint8_t * data24, uint32_t length,
                              bool allVoices)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(sf2Id);
    ISynthSample * smpl = (soundfont == nullptr) ? nullptr : soundfont->getSynthSample(sampleIndex);
    if (smpl == nullptr)
        return;

    // New replacement, or none (the voices of the previous replacement are restored)
    bool previousAllVoices = false;
    for (size_t i = 0; i < _replacedSamples.size(); i++)
    {
        if (_replacedSamples[i].sf2Id == sf2Id && _replacedSamples[i].smpl == smpl)
        {
            previousAllVoices = _replacedSamples[i].allVoices;
            _replacedSamples.erase(_replacedSamples.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    const ReplacedSample * replacement = nullptr;
    if (data16 != nullptr && length > 0)
    {
        ReplacedSample sample;
        sample.sf2Id = sf2Id;
        sample.smpl = smpl;
        sample.data16.assign(data16, data16 + length);
        if (data24 != nullptr)
            sample.data24.assign(data24, data24 + length);

        // Peak as Sound::getPeak
        int32_t max = 0;
        for (uint32_t i = 0; i < length; i++)
        {
            int32_t value = static_cast<int32_t>(data16[i]) * 256 + (data24 == nullptr ? 0 : data24[i]);
            max = SynthMath::max(max, value < 0 ? -value : value);
        }
        sample.peak = static_cast<float>(max) / 8388608.0f;
        sample.allVoices = allVoices;

        _replacedSamples.push_back(sample);
        replacement = &_replacedSamples.back();
    }

    // Voices already playing the sample alone (or all of them)
    bool allTypes = allVoices || previousAllVoices;
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);
    for (int i = 0; i < count1 + count2; ++i)
    {
        Voice * voice = i < count1 ? voices1[i] : voices2[i - count1];
        if ((allTypes || voice->getParam()->getType() != 0) && voice->getParam()->getSf2Id() == sf2Id &&
            voice->getSample() == smpl)
            replaceVoiceData(voice, smpl, replacement);
    }
}

void SynthCore::replaceVoiceData(Voice * voice, ISynthSample * smpl, const ReplacedSample * replacement)
{
    // Copy owned by the voice, with the length of the data it reads
    uint32_t length = voice->getDataLength();
    int16_t * data16 = nullptr;
    uint8_t * data24 = nullptr;
    float peak;
    if (replacement != nullptr)
    {
        if (replacement->data16.size() != length)
            return;
        data16 = new int16_t[length];
        memcpy(data16, replacement->data16.data(), length * sizeof(int16_t));
        if (!replacement->data24.empty())
        {
            data24 = new uint8_t[length];
            memcpy(data24, replacement->data24.data(), length * sizeof(uint8_t));
        }
        peak = replacement->peak;
    }
    else
    {
        // Sample data
        uint32_t sampleLength;
        if (!smpl->loadData())
            return;
        smpl->getData(sampleLength, data16, data24, true);
        if (sampleLength != length)
        {
            delete [] data16;
            delete [] data24;
            return;
        }
        peak = smpl->getPeak();
    }
    voice->replaceData(data16, data24, peak);
}

void SynthCore::processPolyPressureChanged(int channel, int key, int pressure)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getChannel() == channel && voiceParam->getKey() == key)
            voiceParam->processPolyPressureChanged(pressure);
    }
}

void SynthCore::processMonoPressureChanged(int channel, int value)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getChannel() == channel)
            voiceParam->processMonoPressureChanged(value);
    }
}

void SynthCore::processControllerChanged(int channel, int num, int value)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getChannel() == channel)
            voiceParam->processControllerChanged(num, value);
    }

    // Stop required for all voices?
    if (num == 120)
        releaseVoices(-1, -1, channel, -2, true);
    else if (num == 123)
        releaseVoices(-1, -1, channel, -2, false, false, true);
}

void SynthCore::processBendChanged(int channel, float value)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    Voice ** voices1, ** voices2;
    int count1, count2;
    _voices.getVoices(voices1, count1, voices2, count2);

    VoiceParam * voiceParam;
    for (int i = 0; i < count1 + count2; ++i)
    {
        voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
        if (voiceParam->getChannel() == channel)
            voiceParam->processBendChanged(value);
    }
}

void SynthCore::processRPNChanged(int channel, int parameter, int value, bool isRegistered, int trigger)
{
    std::lock_guard<std::recursive_mutex> lock(_voicesMutex);
    if (isRegistered && parameter == 0 && trigger == 4)
    {
        // Bend sensitivity changed
        float semitones = static_cast<float>(value >> 7) + 0.01f * static_cast<float>(value & 0x7F);

        Voice ** voices1, ** voices2;
        int count1, count2;
        _voices.getVoices(voices1, count1, voices2, count2);

        VoiceParam * voiceParam;
        for (int i = 0; i < count1 + count2; ++i)
        {
            voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
            if (voiceParam->getChannel() == channel)
                voiceParam->processBendSensitivityChanged(semitones);
        }
    }
    else if (isRegistered && parameter == 5 && trigger == 4)
    {
        // Modulation depth range changed, for the SFe soundfonts
        Voice ** voices1, ** voices2;
        int count1, count2;
        _voices.getVoices(voices1, count1, voices2, count2);
        for (int i = 0; i < count1 + count2; ++i)
        {
            VoiceParam * voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
            if (voiceParam->getChannel() == channel)
                voiceParam->processModulationDepthRangeChanged(value);
        }
    }
    else if (!isRegistered && (parameter >> 7) == 120)
    {
        // Offset of a generator changed, for the SFe soundfonts
        Voice ** voices1, ** voices2;
        int count1, count2;
        _voices.getVoices(voices1, count1, voices2, count2);
        for (int i = 0; i < count1 + count2; ++i)
        {
            VoiceParam * voiceParam = i < count1 ? voices1[i]->getParam() : voices2[i - count1]->getParam();
            if (voiceParam->getChannel() == channel)
                voiceParam->processGeneratorOffsetChanged(parameter & 0x7F);
        }
    }
}

MidiMode SynthCore::getMidiMode() const
{
    return _context.getMidiValues()->getMidiMode();
}

void SynthCore::render(float * dataL, float * dataR, uint32_t len)
{
    DenormalsDisabled denormalsDisabled;
    while (len > 0)
    {
        // When everything has been returned, compute the chunks covering what remains (as for fluidsynth),
        // as much as the buffers can contain: the frames not asked are always less than a chunk
        if (_outputAvailable == 0)
        {
            uint32_t chunkLength = SynthMath::min(SynthMath::roundToChunks(len), _buses.capacity());
            renderChunks(chunkLength);
            _outputPosition = 0;
            _outputAvailable = chunkLength;
        }

        uint32_t count = SynthMath::min(len, _outputAvailable);
        memcpy(dataL, &_outputL[_outputPosition], count * sizeof(float));
        memcpy(dataR, &_outputR[_outputPosition], count * sizeof(float));
        dataL += count;
        dataR += count;
        len -= count;
        _outputPosition += count;
        _outputAvailable -= count;
    }
}

void SynthCore::renderExact(const Outputs &outputs, uint32_t len)
{
    DenormalsDisabled denormalsDisabled;
    _outputAvailable = 0; // Not rendered by render

    // Channels with their own output
    for (int channel = 0; channel < SynthBuses::CHANNEL_BUS_COUNT; channel++)
        _buses.setChannelBus(channel, outputs.channelLeft[channel] != nullptr && outputs.channelRight[channel] != nullptr);

    // As much as the buffers can contain at once
    for (uint32_t position = 0; position < len; )
    {
        uint32_t count = SynthMath::min(len - position, _buses.capacity());
        renderFrames(outputs, position, count);
        position += count;
    }
}

void SynthCore::renderFrames(const Outputs &outputs, uint32_t position, uint32_t len)
{
    // Include the voices added and remove the voices that are finished (or fade out some of them)
    _voices.prepareComputation();

    // Mix the voices, which compute their chunks when needed
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    _buses.clear(len);
    bool leftInitialized = false;
    bool rightInitialized = false;
    Voice * voice;
    uint32_t voiceChunkCount = 0;
    while ((voice = _voices.getNextVoiceToCompute()) != nullptr)
        voiceChunkCount += _buses.addVoiceFrames(voice, len, leftInitialized, rightInitialized);
    std::chrono::steady_clock::time_point voicesComputed = std::chrono::steady_clock::now();

    // Effects in their output or with the part without effect, possibly clipped (the buffers of the synth being aligned)
    computeEffects(_outputL, _outputR, _buses, len);
    if (outputs.effectsLeft != nullptr && outputs.effectsRight != nullptr)
    {
        if (_isClipping)
        {
            FastMaths::clamp(_outputL, len);
            FastMaths::clamp(_outputR, len);
        }
        memcpy(&outputs.effectsLeft[position], _outputL, len * sizeof(float));
        memcpy(&outputs.effectsRight[position], _outputR, len * sizeof(float));
        memcpy(_outputL, _buses.dataL, len * sizeof(float));
        memcpy(_outputR, _buses.dataR, len * sizeof(float));
    }
    else
    {
        FastMaths::addVectors(_outputL, _buses.dataL, len);
        FastMaths::addVectors(_outputR, _buses.dataR, len);
    }
    if (_isClipping)
    {
        FastMaths::clamp(_outputL, len);
        FastMaths::clamp(_outputR, len);
    }
    memcpy(&outputs.left[position], _outputL, len * sizeof(float));
    memcpy(&outputs.right[position], _outputR, len * sizeof(float));

    // Outputs of the channels
    for (int channel = 0; channel < SynthBuses::CHANNEL_BUS_COUNT; channel++)
    {
        if (_buses.hasChannelBus(channel))
        {
            if (_isClipping)
            {
                FastMaths::clamp(_buses.channelL[channel], len);
                FastMaths::clamp(_buses.channelR[channel], len);
            }
            memcpy(&outputs.channelLeft[channel][position], _buses.channelL[channel], len * sizeof(float));
            memcpy(&outputs.channelRight[channel][position], _buses.channelR[channel], len * sizeof(float));
        }
        else if (outputs.channelLeft[channel] != nullptr && outputs.channelRight[channel] != nullptr)
        {
            // No buffer for it (setMaxBlockSize without channel outputs): silent, the channel being in the main output
            memset(&outputs.channelLeft[channel][position], 0, len * sizeof(float));
            memset(&outputs.channelRight[channel][position], 0, len * sizeof(float));
        }
    }

    // Measures for limiting the voices in real time
    _voices.addComputationTime(std::chrono::duration<double>(voicesComputed - start).count(), voiceChunkCount,
                               std::chrono::duration<double>(std::chrono::steady_clock::now() - voicesComputed).count(),
                               SynthMath::roundToChunks(len) >> COMPUTATION_CHUNK_SHIFT);
}

void SynthCore::renderChunks(uint32_t len)
{
    // Include the voices added and remove the voices that are finished (or fade out some of them)
    _voices.prepareComputation();

    // Compute all voices
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    _buses.clear(len);
    bool leftInitialized = false;
    bool rightInitialized = false;
    Voice * voice;
    uint32_t voiceCount = 0;
    while ((voice = _voices.getNextVoiceToCompute()) != nullptr)
    {
        _buses.addVoice(voice, len, leftInitialized, rightInitialized);
        voiceCount++;
    }
    std::chrono::steady_clock::time_point voicesComputed = std::chrono::steady_clock::now();

    // Effects and clipping
    applyEffects(_outputL, _outputR, _buses, len);
    if (_isClipping)
    {
        FastMaths::clamp(_outputL, len);
        FastMaths::clamp(_outputR, len);
    }

    // Measures for limiting the voices in real time
    uint32_t chunkCount = len >> COMPUTATION_CHUNK_SHIFT;
    _voices.addComputationTime(std::chrono::duration<double>(voicesComputed - start).count(), voiceCount * chunkCount,
                               std::chrono::duration<double>(std::chrono::steady_clock::now() - voicesComputed).count(),
                               chunkCount);
}

void SynthCore::applyEffects(float * dataL, float * dataR, SynthBuses &buses, uint32_t len)
{
    computeEffects(dataL, dataR, buses, len);

    // Add the data with no effects
    FastMaths::addVectors(dataL, buses.dataL, len);
    FastMaths::addVectors(dataR, buses.dataR, len);
}

void SynthCore::computeEffects(float * dataL, float * dataR, SynthBuses &buses, uint32_t len)
{
    // New settings given by configure (taken at the next call if configure is writing them)
    if (_effectConfigurationChanged.load(std::memory_order_relaxed) && tryLock(_effectConfigurationLock))
    {
        SynthCoreConfig configuration = _effectConfiguration;
        _effectConfigurationChanged.store(false, std::memory_order_relaxed);
        unlock(_effectConfigurationLock);
        updateEffects(configuration);
    }

    // The effects are processed chunk by chunk: they decide for each one whether there is something to compute
    // (nothing when they are off). The chunks are the ones of the stream: with the rendering at the frame, the first
    // and the last ones of a call can be parts of chunks.
    const uint32_t firstChunkPosition = _effectPosition;
    auto forEachChunk = [firstChunkPosition, len](const auto &process) {
        for (uint32_t pos = 0, chunkPosition = firstChunkPosition; pos < len; chunkPosition = 0)
        {
            uint32_t count = SynthMath::min(COMPUTATION_CHUNK - chunkPosition, len - pos);
            process(pos, count);
            pos += count;
        }
    };
    _effectPosition = (_effectPosition + len) % COMPUTATION_CHUNK;

    // Copy the data rev + chorus
    memcpy(dataL, buses.dataChoRevL, len * sizeof(float));
    memcpy(dataR, buses.dataChoRevR, len * sizeof(float));

    if (_chorusRev.isOn())
    {
        // Apply chorus
        forEachChunk([&](uint32_t pos, uint32_t count) { _chorusRev.process(&dataL[pos], &dataR[pos], count); });
    }

    // Add the data rev
    FastMaths::addVectors(dataL, buses.dataRevL, len);
    FastMaths::addVectors(dataR, buses.dataRevR, len);

    if (_reverb.isOn())
    {
        // Apply reverb
        forEachChunk([&](uint32_t pos, uint32_t count) { _reverb.process(&dataL[pos], &dataR[pos], count); });
    }

    // Add the data cho, process the effect first
    if (_chorus.isOn())
    {
        // Apply chorus
        forEachChunk([&](uint32_t pos, uint32_t count) {
            _chorus.process(&buses.dataChoL[pos], &buses.dataChoR[pos], count);
        });
    }

    FastMaths::addVectors(dataL, buses.dataChoL, len);
    FastMaths::addVectors(dataR, buses.dataChoR, len);
}
