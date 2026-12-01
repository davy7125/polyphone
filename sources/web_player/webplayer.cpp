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

#include "webplayer.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <new>
#include <string>
#include <vector>
#include "midiprocessor.h"
#include "synthchannels.h"
#include "synthcore.h"
#include "synthsoundfontfile.h"
#include "synthsoundfontset.h"

// Soundfonts at the same time: the current one and the ones replaced whose voices fade out
static const int SOUNDFONT_CAPACITY = 8;

// MIDI channel playing the preset
static const int CHANNEL = 0;

/// Allocations

// A sample whose data cannot be allocated is silent (Sf2Reader allocates with std::nothrow): a failure is noted, so that
// a soundfont too large for the memory is refused instead of being played partly
static bool s_allocationFailed = false;

void * operator new(std::size_t size, const std::nothrow_t &) noexcept
{
    void * pointer = std::malloc(size > 0 ? size : 1);
    if (pointer == nullptr)
        s_allocationFailed = true;
    return pointer;
}

void * operator new[](std::size_t size, const std::nothrow_t &) noexcept
{
    void * pointer = std::malloc(size > 0 ? size : 1);
    if (pointer == nullptr)
        s_allocationFailed = true;
    return pointer;
}

/// Player

namespace
{
// The synth configured as the plugin does, one soundfont played by one channel
struct Player
{
    std::unique_ptr<SynthSoundfontSet> soundfonts;
    std::unique_ptr<SynthCore> core;
    std::unique_ptr<MidiProcessor> midiProcessor;
    std::unique_ptr<SynthChannels> channels;
    SynthCoreConfig configuration;
    int sf2Index = -1;

    // Soundfont being read progressively (pp_open) with the content of its file, released once everything is read
    std::shared_ptr<SynthSoundfontFile> opened;
    char * openedData = nullptr;

    std::vector<float> left, right;
    std::string error;

    ~Player()
    {
        // The voices are deleted before the soundfonts whose data they read
        if (midiProcessor != nullptr)
            midiProcessor->setListener(nullptr);
        channels.reset();
        core.reset();
        midiProcessor.reset();
        opened.reset();
        soundfonts.reset();
        std::free(openedData);
    }
};

Player * s_player = nullptr;

const char * setError(const std::string &error)
{
    s_player->error = error;
    return s_player->error.c_str();
}

void sendMidi(uint8_t status, int data1, int data2)
{
    const unsigned char message[3] = { static_cast<unsigned char>(status | CHANNEL),
                                       static_cast<unsigned char>(std::clamp(data1, 0, 127)),
                                       static_cast<unsigned char>(std::clamp(data2, 0, 127)) };
    s_player->midiProcessor->processMidiMessage(message, 3, false);
}

// The soundfont is played instead of the previous one, whose voices stop quickly (as the plugin replaces a soundfont)
const char * play(const std::shared_ptr<SynthSoundfontFile> &soundfont)
{
    s_player->soundfonts->deleteUnused();
    int index = s_player->soundfonts->add(soundfont);
    if (index < 0)
        return setError("too many soundfonts at the same time");

    if (s_player->sf2Index >= 0)
    {
        s_player->soundfonts->remove(s_player->sf2Index);
        s_player->core->releaseVoices(s_player->sf2Index, -1, -2, -2, true);
    }
    s_player->sf2Index = index;

    // Default values of the controllers used by its modulators, its first preset played by the channel
    s_player->midiProcessor->resetDefaultControllerValues();
    soundfont->applyDefaultControllerValues(*s_player->midiProcessor);
    ISynthInstPrst * preset = soundfont->getPresetCount() > 0 ? soundfont->getPresetAt(0) : nullptr;
    s_player->channels->setChannel(CHANNEL, index,
                                   preset == nullptr ? -1 : preset->getBankNumber() * 128 + preset->getPresetNumber());
    return nullptr;
}

void closeOpened()
{
    s_player->opened.reset();
    std::free(s_player->openedData);
    s_player->openedData = nullptr;
}
}

/// API

WEBPLAYER_EXPORT int pp_init(uint32_t sampleRate)
{
    if (s_player != nullptr)
        return 1;

    s_player = new (std::nothrow) Player();
    if (s_player == nullptr)
        return 0;
    try
    {
        SynthCore::prepareTables();
        s_player->soundfonts.reset(new SynthSoundfontSet(SOUNDFONT_CAPACITY));
        s_player->core.reset(new SynthCore(s_player->soundfonts.get()));
        s_player->midiProcessor.reset(new MidiProcessor());
        s_player->channels.reset(new SynthChannels(s_player->core.get(), s_player->soundfonts.get()));
        s_player->midiProcessor->setListener(s_player->channels.get());
        s_player->core->setMidiValues(s_player->midiProcessor.get());
        s_player->core->setSampleRate(sampleRate > 0 ? sampleRate : 48000);
        s_player->core->setMaxBlockSize(WEBPLAYER_MAX_FRAMES);
        s_player->core->configure(s_player->configuration);
        s_player->left.assign(WEBPLAYER_MAX_FRAMES, 0.0f);
        s_player->right.assign(WEBPLAYER_MAX_FRAMES, 0.0f);
    }
    catch (const std::bad_alloc &)
    {
        delete s_player;
        s_player = nullptr;
        return 0;
    }
    return 1;
}

WEBPLAYER_EXPORT void * pp_malloc(uint32_t size)
{
    return std::malloc(size > 0 ? size : 1);
}

WEBPLAYER_EXPORT void pp_free(void * pointer)
{
    std::free(pointer);
}

WEBPLAYER_EXPORT const char * pp_load(char * data, uint32_t size)
{
    // Everything read at once (structure, then all the samples, decompressed for an sf3), the content being released
    if (s_player == nullptr)
    {
        std::free(data);
        return "not initialized";
    }
    closeOpened();
    s_allocationFailed = false;
    std::string error;
    SynthSoundfontFile * file = nullptr;
    try
    {
        file = SynthSoundfontFile::load(data, size, error);
    }
    catch (const std::bad_alloc &)
    {
        error = "not enough memory";
    }
    std::free(data);
    if (file != nullptr && s_allocationFailed)
    {
        delete file;
        file = nullptr;
        error = "not enough memory";
    }
    if (file == nullptr)
        return setError(error.empty() ? "cannot read the file" : error);
    return play(std::shared_ptr<SynthSoundfontFile>(file));
}

WEBPLAYER_EXPORT const char * pp_open(char * data, uint32_t size)
{
    // Structure only, played at once: the samples are read by pp_load_next, the ones asked by the notes first, and the
    // content is released once everything is read
    if (s_player == nullptr)
    {
        std::free(data);
        return "not initialized";
    }
    closeOpened();
    s_allocationFailed = false;
    std::string error;
    SynthSoundfontFile * file = nullptr;
    try
    {
        file = SynthSoundfontFile::open(data, size, error);
    }
    catch (const std::bad_alloc &)
    {
        error = "not enough memory";
    }
    if (file == nullptr || s_allocationFailed)
    {
        delete file;
        std::free(data);
        return setError(error.empty() ? "not enough memory" : error);
    }
    std::shared_ptr<SynthSoundfontFile> soundfont(file);
    const char * playError = play(soundfont);
    if (playError != nullptr)
    {
        soundfont.reset();
        std::free(data);
        return playError;
    }
    s_player->opened = soundfont;
    s_player->openedData = data;
    return nullptr;
}

WEBPLAYER_EXPORT float pp_load_next(uint32_t maxBytes, uint32_t maxCompressedBytes)
{
    // Next samples of the soundfont opened, one at least: share of the data read, 1 once everything is read, -1 if the
    // memory is missing (the soundfont is then stopped)
    if (s_player == nullptr || s_player->opened == nullptr)
        return 1.0f;
    SynthSoundfontFile * file = s_player->opened.get();
    uint64_t budget = file->hasCompressedSamples() ? maxCompressedBytes : maxBytes;
    uint64_t start = file->getReadSize();
    while (file->loadNextSample() && file->getReadSize() - start < budget) {}
    if (s_allocationFailed || file->hasMemoryError())
    {
        closeOpened();
        if (s_player->sf2Index >= 0)
        {
            s_player->soundfonts->remove(s_player->sf2Index);
            s_player->core->releaseVoices(s_player->sf2Index, -1, -2, -2, true);
            s_player->sf2Index = -1;
        }
        return -1.0f;
    }
    if (!file->isLoaded())
        return file->getLoadedRatio();
    closeOpened();
    return 1.0f;
}

WEBPLAYER_EXPORT const char * pp_get_error()
{
    return s_player == nullptr ? "" : s_player->error.c_str();
}

WEBPLAYER_EXPORT void pp_note_on(int key, int velocity)
{
    if (s_player != nullptr && velocity > 0)
        sendMidi(0x90, key, velocity);
}

WEBPLAYER_EXPORT void pp_note_off(int key)
{
    if (s_player != nullptr)
        sendMidi(0x80, key, 0);
}

WEBPLAYER_EXPORT void pp_all_notes_off()
{
    // Released as with the keys (not cut), the keys held being forgotten
    if (s_player == nullptr)
        return;
    s_player->core->releaseVoices(-1, -1, -2, -2, false);
    s_player->channels->forgetKeys();
}

WEBPLAYER_EXPORT void pp_set_gain(float gain)
{
    if (s_player == nullptr)
        return;
    s_player->configuration.masterGain = gain;
    s_player->core->configure(s_player->configuration);
}

WEBPLAYER_EXPORT void pp_set_real_time(int isRealTime)
{
    if (s_player != nullptr)
        s_player->core->setRealTime(isRealTime != 0);
}

WEBPLAYER_EXPORT int pp_render(uint32_t frameCount)
{
    // The soundfonts replaced whose voices are over are released first
    if (s_player == nullptr)
        return 0;
    s_player->soundfonts->checkRemoved(*s_player->core);
    s_player->soundfonts->deleteUnused();
    frameCount = std::min<uint32_t>(frameCount, WEBPLAYER_MAX_FRAMES);
    SynthCore::Outputs outputs;
    outputs.left = s_player->left.data();
    outputs.right = s_player->right.data();
    s_player->core->renderExact(outputs, frameCount);
    return static_cast<int>(frameCount);
}

WEBPLAYER_EXPORT float * pp_get_left()
{
    return s_player == nullptr ? nullptr : s_player->left.data();
}

WEBPLAYER_EXPORT float * pp_get_right()
{
    return s_player == nullptr ? nullptr : s_player->right.data();
}

WEBPLAYER_EXPORT int pp_get_voice_count()
{
    return s_player == nullptr ? 0 : s_player->core->getVoiceList()->getVoiceCount();
}
