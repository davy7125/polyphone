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

#ifndef VOICE_H
#define VOICE_H

#include <atomic>
#include "synthconstants.h"
#include "voiceparam.h"
#include "enveloppevol.h"
#include "osctriangle.h"
#include "sfesynthesis.h"
#include "isynthlistener.h"
class VoiceContext;

class Voice
{
public:
    // The listener (possibly null) is notified when a sample is played alone
    // The tuning is read in the context of the parameters
    Voice(VoiceParam * voiceParam, ISynthListener * listener = nullptr);
    ~Voice();

    // Initial key is:
    // * -1 when we use "play" for reading a sample
    // >= 0 otherwise (sample, instrument or preset level)
    // Type is:
    // * 1 for a sample
    // * 2 for its stereo part
    // * 0 otherwise (instrument / preset)
    // The note id is shared by all voices started by a same key (stereo parts, layers)
    void initialize(int sf2Id, ISynthSoundfont * soundfont, ISynthInstPrst * prst, ISynthZone * prstZone, ISynthInstPrst * inst, ISynthZone * instZone,
                    ISynthSample * smpl, int8_t channel, int8_t key, int8_t vel, int8_t type, uint32_t audioSmplRate, int token,
                    int noteId);

    // Get the parameter object, for setting or retrieving values
    VoiceParam * getParam() { return _voiceParam; }
    int getNoteId() { return _noteId; }

    // Zones read (null for a sample played alone)
    ISynthZone * getPrstZone() { return _prstZone; }
    ISynthZone * getInstZone() { return _instZone; }

    // Note played legato (monophonic play mode), by the thread computing the voices when they are not computed:
    // - changeKey: the voice plays another key, its pitch gliding during glideChunks chunks (0: no glide) from the one
    //   heard;
    // - startLegato: the voice continues a note played by other voices, with the key heard and the levels of their
    //   envelopes (no attack), from the beginning of the loop (if the sample is looped), with a fade-in during fadeChunks
    //   chunks, the pitch gliding to its key;
    // - crossfadeOut: the voice fades out during fadeChunks chunks, the pitch gliding to a key.
    // The key heard (getHeardKey) is the key of the voice with the glide, the pitch of a key forced by a zone (keynum)
    // never changing.
    void changeKey(int8_t key, uint32_t glideChunks);
    void startLegato(float heardKey, float volumeLevel, float modLevel, uint32_t glideChunks, uint32_t fadeChunks);
    void crossfadeOut(int8_t key, uint32_t glideChunks, uint32_t fadeChunks);
    float getHeardKey() { return static_cast<float>(_voiceParam->getKey()) + _glideOffset; }
    float getVolumeLevel() { return _voiceParam->isSfe() ? _sfe.volumeEnvelope.getLevel() : _volEnvelope.getLevel(); }
    float getModLevel() { return _voiceParam->isSfe() ? _sfe.modEnvelope.getLevel() : _modEnvelope.getLevel(); }

    // Sample read, and the length of its data when the voice started
    ISynthSample * getSample() { return _smpl; }
    uint32_t getDataLength() { return _dataSmplLength; }

    // Data replacing the sample data from the next chunk computed (preview of a processing in the editor), for a voice
    // playing a sample alone (type 1 or 2) which reads a copy: the arrays of the same length (24-bit part possibly null)
    // are then owned by the voice
    void replaceData(int16_t * data16, uint8_t * data24, float peak);

    // Allocate the arrays for computing up to chunkCount chunks at once (not in the audio thread)
    void reserve(uint32_t chunkCount);

    // Release (quick for an exclusive class), asked by any thread and applied by the thread computing the voice, the
    // only one modifying the envelopes
    void release(bool quick = false);

    // Release asked by a note-off: a zone of an SFe soundfont can ignore it (ignoreNoteOff)
    void noteOff();

    // Controller 123: the keys being also released one by one, only for the zones of an SFe soundfont ignoring the note-offs (with
    // the other soundfonts, all voices are released)
    void allNotesOff();
    void finish();
    bool isInRelease()
    {
        return _release || _loopMode == 2 || _releaseRequest.load(std::memory_order_relaxed) != 0 ||
               (_crossfadeLength > 0 && !_isCrossfadeIn);
    }
    bool isFinished() { return _isFinished; }

    // Stop the voice with a linear fade (FADE_OUT_DURATION) whatever its state, to free the polyphony or the processor
    void fadeOut();
    bool isFadingOut() { return _fadeOutLength > 0; }

    // Current amplitude (relative, for comparing the voices), and whether the voice has just started
    float getAmplitude() { return _volumeCoeff * _smplPeak; }
    bool isYoung() { return _computedChunks < _youngChunkCount; }

    void setGain(float gain);

    // Generate data (pan, chorus and reverb not done), len being a multiple of COMPUTATION_CHUNK
    // within the reserved chunks
    // Return false if the voice is silent: the data is then not written
    bool generateData(float *data, uint32_t len);

    // Rendering at the frame (SynthCore::renderExact): frames of the last chunk computed that have not been mixed yet,
    // with what SynthBuses needs for mixing them as the other frames of their chunk. Empty with the other renderings.
    struct PendingFrames
    {
        alignas(BUFFER_ALIGNMENT) float data[COMPUTATION_CHUNK];
        uint32_t position; // First frame not mixed
        uint32_t length;   // Frames not mixed
        float coefficients[8];
        bool hasLeft, hasRight, isAudible;
    };
    PendingFrames &getPendingFrames() { return _pendingFrames; }

    // Maths
    static void prepareTables();

private:
    ISynthListener * _listener;
    const VoiceContext * _context;

    // Oscillators and envelopes
    OscTriangle _modLFO, _vibLFO;
    EnveloppeVol _volEnvelope, _modEnvelope;

    // Sound data and parameters
    ISynthZone * _prstZone;
    ISynthZone * _instZone;
    ISynthSample * _smpl;
    int16_t * _dataSmpl16;
    uint8_t * _dataSmpl24;
    uint32_t _dataSmplLength;
    uint32_t _smplRate, _audioSmplRate;
    float _smplPeak;
    float _smplScale; // Factor of the sample data
    float _audioSmplRateInv;
    float _gain;
    VoiceParam * _voiceParam;
    int _token;
    int _noteId;
    char _loopMode;

    // Data replacing the sample data, applied by the thread computing the voice
    struct ReplacedData
    {
        int16_t * data16;
        uint8_t * data24;
        float peak;
    };
    std::atomic<ReplacedData *> _replacedData;
    void applyReplacedData();
    static void deleteReplacedData(ReplacedData * replacedData);

    // Sample playback
    bool _release;
    std::atomic<int> _releaseRequest; // 0: none, 1: release, 2: quick release, 3: note-off (SFe), 4: all notes off (SFe)
    bool _isFinished;
    uint32_t _computedChunks, _youngChunkCount;
    uint32_t _fadeOutLength, _fadeOutPosition, _fadeOutChunkCount; // Chunks
    unsigned char _sampleRootKey;

    // Legato: glide (offset in keys from the key played, going to its target by a step at each chunk), crossfade (fade-in
    // or fade-out, in chunks) and start at the beginning of the loop
    float _glideOffset, _glideTarget, _glideStep;
    uint32_t _crossfadeLength, _crossfadePosition;
    bool _isCrossfadeIn;
    bool _startsAtLoop;
    void setGlide(float offset, uint32_t glideChunks); // From an offset to _glideTarget
    float getGlideCents(int playedNote, int32_t scaleTuning); // Pitch of the current offset, from the key played
    uint32_t _currentSmplPos, _elapsedSmplPos;
    double _time;
    float (*_sincWindow)[RESAMPLING_ORDER];

    // Saved state for resampling
    int16_t _srcData16[RESAMPLING_ORDER];
    uint8_t _srcData24[RESAMPLING_ORDER];
    uint64_t _lastDistanceFraction; // Fixed point, 32 bits for the fraction
    int32_t _moreAvailable;

    // Save state for the low pass filter, and its coefficients for a frequency and a resonance
    float _x1, _x2, _y1, _y2;
    float _filterFrequency, _filterInvQ;
    float _filterCoeffs[3];
    bool _isFilterOn;

    // Evolving volume coefficient
    float _volumeCoeff;

    // Frames computed and not mixed yet (rendering at the frame)
    PendingFrames _pendingFrames;

    // Arrays
    uint32_t _arrayLength;
    float * _dataVolArray;
    float * _dataModArray;
    float * _modLfoArray;
    float * _vibLfoArray;

    alignas(32) static float s_sinc_tables[8][RESAMPLING_SUBDIVISION][RESAMPLING_ORDER]; // Aligned for multiply8
    static float s_floatConversionCoef24;

    // Voice of an SFe soundfont (voicesfe.cpp)
    SfeVoiceState _sfe;
    void initializeSfe();
    void updateSfeParameters();
    void applySfeRelease(bool quick);
    bool generateSfeData(float * data, uint32_t len);
    void getSfeData(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24);

    void deleteArrays();
    void applyRelease(bool quick);
    void applyFades(float &coefficient); // Crossfade and fade-out, for the next chunk
    template<bool IS_24_BITS>
    void resample(float * pData, float * pDataEnd, uint64_t fixedGap, uint32_t loopStart, uint32_t loopEnd,
                  float (*sincWindow)[RESAMPLING_ORDER]); // One chunk
    void getData(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24);
    void getDataWithLoop(uint32_t goOn, uint32_t loopStart, uint32_t loopEnd, int16_t * &srcData16, uint8_t * &srcData24);
    bool biQuadCoefficients(float *coeffs, float freq, float inv_Q);
    static int whichSincTable(unsigned char sampleRootKey, double shift);
};

#endif // VOICE_H
