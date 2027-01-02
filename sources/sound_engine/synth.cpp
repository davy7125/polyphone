/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2024 Davy Triponney                                **
**                2014      Andrea Celani                                 **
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

#include "synth.h"
#include <QThread>
#include "fastmaths.h"
#include "synthmath.h"

Synth::Synth(ISynthSoundfonts * soundfonts, QRecursiveMutex * mutexSoundfonts) : QObject(nullptr),
    _mutexSoundfonts(mutexSoundfonts),
    _soundfonts(soundfonts),
    _core(soundfonts, this),
    _transposition(0),
    _soundEngines(nullptr),
    _soundEngineCount(0),
    _bufferSize(0),
    _preparedLength(0),
    _outputL(nullptr),
    _outputR(nullptr),
    _outputCapacity(0),
    _outputPosition(0),
    _outputAvailable(0)
{
    _core.setMidiValues(&_midiValues);
}

Synth::~Synth()
{
    destroySoundEngines();
    FastMaths::deleteAlignedBuffer(_outputL);
    FastMaths::deleteAlignedBuffer(_outputR);
}

void Synth::destroySoundEngines()
{
    if (_soundEngineCount == 0)
        return;

    // Stop sound engines
    for (int i = 0; i < _soundEngineCount; i++)
        _soundEngines[i]->stop();

    // Stop threads
    for (int i = 0; i < _soundEngineCount; i++)
        _soundEngines[i]->thread()->quit();

    // Delete sound engines and threads
    for (int i = 0; i < _soundEngineCount; i++)
    {
        QThread * thread = _soundEngines[i]->thread();
        thread->wait(50);
        delete _soundEngines[i];
        delete thread;
    }
    delete [] _soundEngines;
}

void Synth::createSoundEngines()
{
    _buses.reserve(_bufferSize);
    _core.setMaxBlockSize(_bufferSize);

    // Output: the frames not returned (less than a chunk if the length asked does not change) followed by the
    // chunks computed, written at an aligned position
    FastMaths::deleteAlignedBuffer(_outputL);
    FastMaths::deleteAlignedBuffer(_outputR);
    _outputCapacity = _buses.capacity() + COMPUTATION_CHUNK + BUFFER_ALIGNMENT / sizeof(float);
    _outputL = FastMaths::newAlignedBuffer(_outputCapacity);
    _outputR = FastMaths::newAlignedBuffer(_outputCapacity);
    _outputPosition = 0;
    _outputAvailable = 0;
    _preparedLength = 0;

    _soundEngineCount = qMax(QThread::idealThreadCount() - 1, 1);
    _soundEngines = new SoundEngine * [_soundEngineCount];
    //qWarning() << _soundEngineCount << "sound engines created";

    for (int i = 0; i < _soundEngineCount; i++)
    {
        SoundEngine * soundEngine = new SoundEngine(_bufferSize);
        soundEngine->moveToThread(new QThread());
        soundEngine->thread()->start(QThread::HighPriority);
        QMetaObject::invokeMethod(soundEngine, "start");
        _soundEngines[i] = soundEngine;
    }

    _core.getVoiceList()->setThreadCount(_soundEngineCount);
    SoundEngine::initialize(_core.getVoiceList());

    // The sound engines start computing at the first call of readData, which knows the length to prepare
}

int Synth::play(EltID id, int channel, int key, int velocity)
{
    //qWarning() << "PLAY on channel" << channel << "key" << key << "vel" << velocity << id.toString();

    // Keys of the keyboard and of the MIDI input, transposed
    bool isHeldKey = key >= 0 && key <= 127 && channel >= -1 && channel <= 15;

    // Possibly release voices
    if (velocity == 0)
    {
        if (isHeldKey)
            releaseHeldNotes(id, channel, key);
        else
        {
            if (key == -2)
                forgetHeldNotes(id.indexSf2, id.indexElt, channel);
            _core.releaseVoices(id.indexSf2, id.indexElt, channel, key, false, key >= 0);
        }
        return -1;
    }

    // A key is pressed, the soundfonts must not change while the voices are prepared
    QMutexLocker mutexLocker(_mutexSoundfonts);  // Will do nothing if _mutexSoundfonts is null
    if (isHeldKey)
    {
        key = holdNote(id, channel, key);
        if (key < 0)
            return -1;
    }

    int playingToken = -1;
    switch (id.typeElement)
    {
    case elementSmpl:
        playingToken = _core.playSample(id.indexSf2, id.indexElt, channel, key, velocity);
        break;
    case elementInst: case elementInstSmpl:
        _core.playInstrument(id.indexSf2, id.indexElt, channel, key, velocity);
        break;
    case elementPrst: case elementPrstInst:
        _core.playPreset(id.indexSf2, id.indexElt, channel, key, velocity);
        break;
    default:
        break;
    }

    return playingToken;
}

static bool isHeldNoteMatching(int sf2Index, int eltIndex, int filterSf2Index, int filterEltIndex)
{
    // Same filters as SynthCore::releaseVoices: -1 for all soundfonts or all elements
    return (filterSf2Index == -1 || sf2Index == filterSf2Index) && (filterEltIndex == -1 || eltIndex == filterEltIndex);
}

bool Synth::isPercussion(EltID id)
{
    // Drum preset
    if ((id.typeElement != elementPrst && id.typeElement != elementPrstInst) || id.indexElt < 0)
        return false;
    ISynthSoundfont * soundfont = _soundfonts->getSynthSoundfont(id.indexSf2);
    ISynthInstPrst * preset = soundfont == nullptr ? nullptr : soundfont->getSynthPreset(id.indexElt);
    return preset != nullptr && isDrumBank(preset->getBankNumber(), soundfont->getFormat());
}

int Synth::holdNote(EltID id, int channel, int key)
{
    // Transposition, except for the percussions
    int playedKey = key;
    if (!isPercussion(id))
        playedKey += _transposition.load(std::memory_order_relaxed);

    std::lock_guard<std::mutex> lock(_heldNotesMutex);
    std::vector<HeldNote> &notes = _heldNotes[channel + 1][key];
    for (size_t i = 0; i < notes.size(); i++)
    {
        if (notes[i].sf2Index == id.indexSf2 && notes[i].eltIndex == id.indexElt)
        {
            // Element played again by the same key: its previous note is first stopped if the key played changed
            if (notes[i].playedKey != playedKey)
                _core.releaseVoices(id.indexSf2, id.indexElt, channel, notes[i].playedKey, false, true);
            notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }

    if (playedKey < 0 || playedKey > 127)
        return -1;
    HeldNote note;
    note.sf2Index = id.indexSf2;
    note.eltIndex = id.indexElt;
    note.playedKey = playedKey;
    notes.push_back(note);
    return playedKey;
}

void Synth::releaseHeldNotes(EltID id, int channel, int key)
{
    // Notes started by the key, released with the key they played (nothing if the key played nothing)
    std::lock_guard<std::mutex> lock(_heldNotesMutex);
    std::vector<HeldNote> &notes = _heldNotes[channel + 1][key];
    for (size_t i = 0; i < notes.size();)
    {
        if (isHeldNoteMatching(notes[i].sf2Index, notes[i].eltIndex, id.indexSf2, id.indexElt))
        {
            _core.releaseVoices(id.indexSf2, id.indexElt, channel, notes[i].playedKey, false, true);
            notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(i));
        }
        else
            i++;
    }
}

void Synth::forgetHeldNotes(int sf2Index, int eltIndex, int channel)
{
    // Channel -2 for all channels, as SynthCore::releaseVoices
    if (channel != -2 && (channel < -1 || channel > 15))
        return;
    int firstChannel = (channel == -2 ? -1 : channel);
    int lastChannel = (channel == -2 ? 15 : channel);

    std::lock_guard<std::mutex> lock(_heldNotesMutex);
    for (int c = firstChannel; c <= lastChannel; c++)
    {
        for (int key = 0; key < 128; key++)
        {
            std::vector<HeldNote> &notes = _heldNotes[c + 1][key];
            for (size_t i = 0; i < notes.size();)
            {
                if (isHeldNoteMatching(notes[i].sf2Index, notes[i].eltIndex, sf2Index, eltIndex))
                    notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(i));
                else
                    i++;
            }
        }
    }
}

void Synth::stop(bool allChannels, bool fast)
{
    forgetHeldNotes(-1, -1, allChannels ? -2 : -1);
    _core.stop(allChannels, fast);
}

void Synth::releaseChannel(int channel, bool fast)
{
    forgetHeldNotes(-1, -1, channel);
    _core.releaseVoices(-1, -1, channel, -2, fast);
}

void Synth::releaseSoundfont(int sf2Index, bool fast)
{
    forgetHeldNotes(sf2Index, -1, -2);
    _core.releaseVoices(sf2Index, -1, -2, -2, fast);
}

bool Synth::hasVoices(int sf2Index)
{
    return _core.hasVoices(sf2Index);
}

void Synth::setChannelGain(int channel, float gain)
{
    _core.setChannelGain(channel, gain);
}

void Synth::configure(const SynthCoreConfig &configuration)
{
    _core.configure(configuration);
}

void Synth::setIMidiValues(IMidiValues * midiValues)
{
    _midiValues.setInputValues(midiValues);
}

void Synth::setMidiFileValues(IMidiValues * midiValues)
{
    _midiValues.setFileValues(midiValues);
}

Synth::MidiValues::MidiValues() :
    _inputValues(&_defaultValues),
    _fileValues(&_defaultValues)
{}

IMidiValues * Synth::MidiValues::getValues(int &channel)
{
    if (channel < MIDI_FILE_CHANNEL_OFFSET)
        return _inputValues.load(std::memory_order_relaxed);
    channel -= MIDI_FILE_CHANNEL_OFFSET;
    return _fileValues.load(std::memory_order_relaxed);
}

int Synth::MidiValues::getControllerValue(int channel, int controllerNumber)
{
    return getValues(channel)->getControllerValue(channel, controllerNumber);
}

float Synth::MidiValues::getBendValue(int channel)
{
    return getValues(channel)->getBendValue(channel);
}

float Synth::MidiValues::getBendSensitivityValue(int channel)
{
    return getValues(channel)->getBendSensitivityValue(channel);
}

int Synth::MidiValues::getModulationDepthRange(int channel)
{
    return getValues(channel)->getModulationDepthRange(channel);
}

int Synth::MidiValues::getGeneratorOffset(int channel, int generator)
{
    return getValues(channel)->getGeneratorOffset(channel, generator);
}

MidiMode Synth::MidiValues::getMidiMode()
{
    // Only used with the instruments of the editor: the MIDI file player chooses its presets
    return _inputValues.load(std::memory_order_relaxed)->getMidiMode();
}

int Synth::MidiValues::getMonoPressure(int channel)
{
    return getValues(channel)->getMonoPressure(channel);
}

int Synth::MidiValues::getPolyPressure(int channel, int key)
{
    return getValues(channel)->getPolyPressure(channel, key);
}

int Synth::MidiValues::getNoteOffVelocity(int channel, int key)
{
    return getValues(channel)->getNoteOffVelocity(channel, key);
}

void Synth::setSampleGain(double gain)
{
    _core.setSampleGain(gain);
}

void Synth::setStereo(bool isStereoEnabled)
{
    _core.setStereo(isStereoEnabled);
}

bool Synth::isStereoEnabled()
{
    return _core.isStereoEnabled();
}

void Synth::setLoopEnabled(bool isEnabled)
{
    _core.setLoopEnabled(isEnabled);
}

void Synth::setSinus(bool isOn, int rootKey)
{
    _sinus.setPitch(rootKey);
    if (isOn)
        _sinus.on();
    else
        _sinus.off();
}

void Synth::setSampleData(EltID id, const qint16 * data16, const quint8 * data24, quint32 length, bool allVoices)
{
    // The soundfonts must not change while the voices are updated
    QMutexLocker mutexLocker(_mutexSoundfonts); // Will do nothing if _mutexSoundfonts is null
    _core.setSampleData(id.indexSf2, id.indexElt, data16, data24, length, allVoices);
}

void Synth::setStartLoop(quint32 startLoop, bool withLinkedSample)
{
    _core.setStartLoop(startLoop, withLinkedSample);
}

void Synth::setEndLoop(quint32 endLoop, bool withLinkedSample)
{
    _core.setEndLoop(endLoop, withLinkedSample);
}

void Synth::setPitchCorrection(qint16 correction, bool withLinkedSample)
{
    _core.setPitchCorrection(correction, withLinkedSample);
}

bool Synth::processKey(int channel, int key, int vel)
{
    Q_UNUSED(channel)
    Q_UNUSED(key)
    Q_UNUSED(vel)
    return false;
}

bool Synth::processPolyPressureChanged(int channel, int key, int pressure)
{
    // Pressure of the keys played by a key held
    if (key >= 0 && key <= 127 && channel >= -1 && channel <= 15)
    {
        std::lock_guard<std::mutex> lock(_heldNotesMutex);
        const std::vector<HeldNote> &notes = _heldNotes[channel + 1][key];
        for (size_t i = 0; i < notes.size(); i++)
        {
            // Once per key played
            bool isFirst = true;
            for (size_t j = 0; j < i && isFirst; j++)
                isFirst = (notes[j].playedKey != notes[i].playedKey);
            if (isFirst)
                _core.processPolyPressureChanged(channel, notes[i].playedKey, pressure);
        }
    }
    else
        _core.processPolyPressureChanged(channel, key, pressure);
    return false;
}

bool Synth::processMonoPressureChanged(int channel, int value)
{
    _core.processMonoPressureChanged(channel, value);
    return false;
}

bool Synth::processControllerChanged(int channel, int num, int value)
{
    _core.processControllerChanged(channel, num, value);
    return false;
}

bool Synth::processBendChanged(int channel, float value)
{
    _core.processBendChanged(channel, value);
    return false;
}

bool Synth::processRPNChanged(int channel, int parameter, int value, bool isRegistered, int trigger)
{
    _core.processRPNChanged(channel, parameter, value, isRegistered, trigger);
    return false;
}

bool Synth::processProgramChanged(int channel, quint16 bank, quint8 preset)
{
    Q_UNUSED(channel)
    Q_UNUSED(bank)
    Q_UNUSED(preset)
    return false;
}

void Synth::setSampleRateAndBufferSize(quint32 sampleRate, quint32 bufferSize)
{
    // Mutex not mandatory: no data generation when "setFormat" is called
    _core.setSampleRate(sampleRate); // Voices are stopped
    _sinus.setSampleRate(sampleRate);
    _recorder.setSampleRate(sampleRate);
    _filePlayer.setSampleRate(sampleRate);
    _outputAvailable = 0; // Frames computed with the previous sample rate

    // Update buffer size
    bufferSize *= 2;
    if (_bufferSize != bufferSize)
    {
        _bufferSize = bufferSize;
        destroySoundEngines();
        createSoundEngines();
    }
}

void Synth::readData(float * dataL, float * dataR, quint32 len)
{
    if (_soundEngineCount == 0)
    {
        memset(dataL, 0, len * sizeof(float));
        memset(dataR, 0, len * sizeof(float));
        return;
    }

    DenormalsDisabled denormalsDisabled;

    // Chunks computed by the sound engines since the previous call
    VoiceList * voices = _core.getVoiceList();
    quint32 computedLength = _preparedLength;
    if (computedLength > 0)
    {
        // No more voice processing (will not stop immediately)
        voices->endComputation();
        for (int i = 0; i < _soundEngineCount; ++i)
            _soundEngines[i]->endCurrentProcessing();

        // Get the data of all sound engines, even if they are still working
        _soundEngines[0]->copyData(_buses, computedLength);
        for (int i = 1; i < _soundEngineCount; i++)
            _soundEngines[i]->addData(_buses, computedLength);

        // Time spent by the sound engines, for limiting the voices in real time
        double totalSeconds = 0;
        uint32_t totalVoiceChunkCount = 0;
        for (int i = 0; i < _soundEngineCount; i++)
        {
            double seconds;
            uint32_t voiceChunkCount;
            _soundEngines[i]->getComputationTime(seconds, voiceChunkCount);
            totalSeconds += seconds;
            totalVoiceChunkCount += voiceChunkCount;
        }
        voices->addComputationTime(totalSeconds, totalVoiceChunkCount, 0, 0);
    }

    // Frames that will remain after this call, the chunks missing now being silent (first call or longer length)
    quint32 available = _outputAvailable + computedLength;
    quint32 remaining = len > available ? SynthMath::roundToChunks(len - available) + available - len : available - len;

    // Tell the sound engines to restart (or continue) the processing with the chunks missing for a next call of
    // the same length, which must fit after the remaining frames
    _preparedLength = 0;
    if (remaining < len)
    {
        quint32 alignment = BUFFER_ALIGNMENT / sizeof(float);
        quint32 freeLength = _outputCapacity - (remaining + alignment - 1) / alignment * alignment;
        _preparedLength = qMin(qMin(SynthMath::roundToChunks(len - remaining), _buses.capacity()),
                               (freeLength >> COMPUTATION_CHUNK_SHIFT) << COMPUTATION_CHUNK_SHIFT);
    }
    if (_preparedLength > 0)
    {
        voices->prepareComputation();
        for (int i = 0; i < _soundEngineCount; ++i)
            _soundEngines[i]->prepareData(_preparedLength);
    }

    // Effects for the data gathered
    if (computedLength > 0)
        appendOutput(computedLength);

    // Return the data, possibly completed by silent chunks
    quint32 done = 0;
    while (true)
    {
        quint32 count = qMin(len - done, _outputAvailable);
        memcpy(&dataL[done], &_outputL[_outputPosition], count * sizeof(float));
        memcpy(&dataR[done], &_outputR[_outputPosition], count * sizeof(float));
        _outputPosition += count;
        _outputAvailable -= count;
        done += count;
        if (done == len)
            break;

        quint32 chunkLength = qMin(SynthMath::roundToChunks(len - done), _buses.capacity());
        _buses.clear(chunkLength);
        appendOutput(chunkLength);
    }

    // Possible level meter and recording
    _peakMeter.process(dataL, dataR, len);
    _recorder.process(dataL, dataR, len);

    // Possible audio file, added after the recording
    _filePlayer.process(dataL, dataR, len);
}

void Synth::appendOutput(quint32 len)
{
    // The frames not returned are moved just before an aligned position, where the new frames are written
    quint32 alignment = BUFFER_ALIGNMENT / sizeof(float);
    quint32 position = (_outputAvailable + alignment - 1) / alignment * alignment;
    if (_outputPosition + _outputAvailable != position)
    {
        memmove(&_outputL[position - _outputAvailable], &_outputL[_outputPosition], _outputAvailable * sizeof(float));
        memmove(&_outputR[position - _outputAvailable], &_outputR[_outputPosition], _outputAvailable * sizeof(float));
        _outputPosition = position - _outputAvailable;
    }
    float * dataL = &_outputL[position];
    float * dataR = &_outputR[position];

    // Apply chorus / reverb on the gathered data
    _core.applyEffects(dataL, dataR, _buses, len);

    // Add calibrating sinus
    _sinus.addData(dataL, dataR, len);

    // Clipping
    FastMaths::clamp(dataL, len);
    FastMaths::clamp(dataR, len);

    _outputAvailable += len;
}

void Synth::setMaxPolyphony(int maxPolyphony)
{
    if (maxPolyphony == _core.getVoiceList()->getMaxPolyphony())
        return;

    // The voices are allocated again: the sound engines must not use them meanwhile
    bool hasSoundEngines = _soundEngineCount > 0;
    if (hasSoundEngines)
        destroySoundEngines();
    _core.setMaxPolyphony(maxPolyphony);
    if (hasSoundEngines)
        createSoundEngines();
}

void Synth::setRealTime(bool isRealTime)
{
    _core.setRealTime(isRealTime);
}

void Synth::waitForComputation()
{
    for (int i = 0; i < _soundEngineCount; i++)
        while (!_soundEngines[i]->isIdle())
            QThread::yieldCurrentThread();
}

void Synth::onSamplePositionChanged(uint32_t position)
{
    emit currentPosChanged(position);
}

void Synth::onSampleReadFinished(int token)
{
    emit readFinished(token);
}
