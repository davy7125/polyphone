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

#ifndef SYNTH_H
#define SYNTH_H

#include "basetypes.h"
#include "synthcore.h"
#include "soundengine.h"
#include "calibrationsinus.h"
#include "imidilistener.h"
#include "fileplayer.h"
#include "recorder.h"
#include <mutex>
#include <vector>

// The channels 0 to 15 of the MIDI file player are the channels 16 to 31 of the synth, with their own controller values
#define MIDI_FILE_CHANNEL_OFFSET 16

// Synth of the editor: SynthCore with the voices computed by several threads, the calibration sinus for the samples,
// the recording and the Qt signals
class Synth : public QObject, public IMidiListener, public ISynthListener
{
    Q_OBJECT

public:
    Synth(ISynthSoundfonts * soundfonts, QRecursiveMutex * mutexSoundfonts);
    ~Synth() override;

    // Executed by the main thread (thread 1)
    void configure(const SynthCoreConfig &configuration);

    // Transposition in semitones of the keys played on the channels -1 to 15 (keyboard, MIDI input), except for the
    // percussions (presets of the bank 128), the MIDI file player having its own: a key is released with the
    // transposition it had when it started
    void setTransposition(int semitones) { _transposition.store(semitones, std::memory_order_relaxed); }
    void setIMidiValues(IMidiValues * midiValues); // Not deleted by the synth (null: default values)
    void setMidiFileValues(IMidiValues * midiValues); // Same for the channels of the MIDI file player
    int play(EltID id, int channel, int key, int velocity);
    void stop(bool allChannels, bool fast);
    void releaseChannel(int channel, bool fast);
    void releaseSoundfont(int sf2Index, bool fast); // All voices of a soundfont
    bool hasVoices(int sf2Index); // Voices reading the sample data of a soundfont
    void setChannelGain(int channel, float gain); // dB

    // Configuration for reading samples
    void setSampleGain(double gain);
    void setStereo(bool isStereoEnabled);
    bool isStereoEnabled();
    void setLoopEnabled(bool isEnabled);
    void setSinus(bool isOn, int rootKey);

    // Preview of a processing of a sample (equalizer, timbre view): data played instead of the sample data when the
    // sample is played alone, or by all voices if allVoices is true (same length, 16 bits plus the 8 least significant
    // bits possibly null), null to read the sample data again
    void setSampleData(EltID id, const qint16 * data16, const quint8 * data24, quint32 length, bool allVoices = false);

    // Editing parameters of the playing samples
    void setStartLoop(quint32 startLoop, bool withLinkedSample);
    void setEndLoop(quint32 endLoop, bool withLinkedSample);
    void setPitchCorrection(qint16 correction, bool withLinkedSample);

    // Record
    Recorder * getRecorder() { return &_recorder; }

    // Peaks of the output for the level meter of the virtual keyboard, computed only if enabled
    PeakMeter * getPeakMeter() { return &_peakMeter; }

    // Audio file played along with the output, which is not recorded
    FilePlayer * getFilePlayer() { return &_filePlayer; }

    // Sample rate of the audio output, also used by the records
    quint32 getSampleRate() { return _core.getSampleRate(); }

    // MIDI signals (thread 2)
    bool processKey(int channel, int key, int vel) override;
    bool processPolyPressureChanged(int channel, int key, int pressure) override;
    bool processMonoPressureChanged(int channel, int value) override;
    bool processControllerChanged(int channel, int num, int value) override;
    bool processBendChanged(int channel, float value) override;
    bool processProgramChanged(int channel, quint16 bank, quint8 preset) override;
    bool processRPNChanged(int channel, int parameter, int value, bool isRegistered, int trigger) override;

    // Following functions are executed by the audio server (thread 3)
    // Any length can be read: the voices are computed by whole chunks (COMPUTATION_CHUNK), the frames not asked being
    // returned first by the next call
    void setSampleRateAndBufferSize(quint32 sampleRate, quint32 bufferSize);
    void readData(float *dataL, float *dataR, quint32 len);

    // Polyphony, the voices being allocated for it (while the audio server is stopped), and real time (by default) or
    // offline rendering (see SynthCore)
    void setMaxPolyphony(int maxPolyphony);
    void setRealTime(bool isRealTime);

    // Offline rendering: wait until all voices of the next buffer are computed, before readData
    // (in real time, the voices not computed in time are skipped)
    void waitForComputation();

    // ISynthListener implementation (sound engine threads)
    void onSamplePositionChanged(uint32_t position) override;
    void onSampleReadFinished(int token) override;

signals:
    void currentPosChanged(quint32 pos);
    void readFinished(int token);

private:
    // Values read by the voices: the ones of the MIDI input, or of the MIDI file player for its channels
    class MidiValues: public IMidiValues
    {
    public:
        MidiValues();
        void setInputValues(IMidiValues * midiValues) { _inputValues.store(midiValues == nullptr ? &_defaultValues : midiValues); }
        void setFileValues(IMidiValues * midiValues) { _fileValues.store(midiValues == nullptr ? &_defaultValues : midiValues); }

        int getControllerValue(int channel, int controllerNumber) override;
        float getBendValue(int channel) override;
        float getBendSensitivityValue(int channel) override;
        int getModulationDepthRange(int channel) override;
        int getGeneratorOffset(int channel, int generator) override;
        MidiMode getMidiMode() override;
        int getMonoPressure(int channel) override;
        int getPolyPressure(int channel, int key) override;
        int getNoteOffVelocity(int channel, int key) override;

    private:
        IMidiValues * getValues(int &channel);

        DummyMidiDevice _defaultValues;
        std::atomic<IMidiValues *> _inputValues;
        std::atomic<IMidiValues *> _fileValues;
    };

    void destroySoundEngines();
    void createSoundEngines();
    void appendOutput(quint32 len);

    // Notes started by a key held on the channels -1 to 15: element playing (same filter as the core) and key played
    struct HeldNote
    {
        int sf2Index;
        int eltIndex;
        int playedKey;
    };
    bool isPercussion(EltID id); // The soundfonts must not change
    int holdNote(EltID id, int channel, int key); // Key to play, -1 if nothing is played
    void releaseHeldNotes(EltID id, int channel, int key);
    void forgetHeldNotes(int sf2Index, int eltIndex, int channel); // Voices released by another way

    // Soundfonts and synth
    QRecursiveMutex * _mutexSoundfonts;
    ISynthSoundfonts * _soundfonts;
    SynthCore _core;
    MidiValues _midiValues;

    // Transposition, notes started by the keys held on the channels -1 to 15
    std::atomic<int> _transposition;
    std::vector<HeldNote> _heldNotes[17][128];
    std::mutex _heldNotesMutex;

    // Sound engines computing the voices
    SoundEngine ** _soundEngines;
    int _soundEngineCount;
    quint32 _bufferSize;

    // Copy of the sound engine data
    SynthBuses _buses;
    quint32 _preparedLength; // Frames being computed by the sound engines for the next call

    // Data after the effects, aligned as the buses: frames computed and not returned yet
    float * _outputL, * _outputR;
    quint32 _outputCapacity;
    quint32 _outputPosition;
    quint32 _outputAvailable;

    // Post-processing
    CalibrationSinus _sinus;
    Recorder _recorder;
    PeakMeter _peakMeter;
    FilePlayer _filePlayer;
};

#endif // SYNTH_H
