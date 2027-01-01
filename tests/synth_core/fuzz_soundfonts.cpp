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

// Read and play soundfonts that have been truncated or modified at random, in search of crashes and of memory errors (built
// with AddressSanitizer). A soundfont that cannot be read is not an error.
// Usage: fuzz_soundfonts <seconds> <seed> <soundfont> [<soundfont>...]
// The soundfont being tested is written in fuzz_<seed>.bin, for reproducing a crash with the duration 0.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "midiprocessor.h"
#include "synthchannels.h"
#include "synthcore.h"
#include "synthsoundfontfile.h"
#include "synthsoundfontset.h"

static const uint32_t BLOCK_SIZE = 512;

static bool play(const std::shared_ptr<SynthSoundfontFile> &soundfont)
{
    SynthSoundfontSet soundfonts;
    SynthCore core(&soundfonts);
    MidiProcessor processor;
    SynthChannels channels(&core, &soundfonts);
    processor.setListener(&channels);
    core.setMidiValues(&processor);
    core.configure(SynthCoreConfig());
    core.setSampleRate(48000);
    core.setMaxBlockSize(BLOCK_SIZE);
    const int index = soundfonts.add(soundfont);

    // The first presets, on some keys
    std::vector<float> dataL(BLOCK_SIZE), dataR(BLOCK_SIZE);
    bool isValid = true;
    for (int i = 0; i < std::min(soundfont->getPresetCount(), 24); i++)
    {
        ISynthInstPrst * preset = soundfont->getPresetAt(i);
        channels.setChannel(0, index, preset->getBankNumber() * 128 + preset->getPresetNumber() % 128);
        for (int key = 36; key <= 84; key += 12)
            processor.processKeyOn(0, key, 100);
        processor.processControllerChanged(true, 0, 1, 100);
        for (int block = 0; block < 4; block++)
        {
            core.render(dataL.data(), dataR.data(), BLOCK_SIZE);
            for (uint32_t j = 0; j < BLOCK_SIZE; j++)
                isValid = isValid && std::isfinite(dataL[j]) && std::isfinite(dataR[j]);
            if (block == 1)
                for (int key = 36; key <= 84; key += 12)
                    processor.processKeyOff(0, key, MidiProcessor::DEFAULT_NOTE_OFF_VELOCITY);
        }
    }
    return isValid;
}

static void mutate(std::vector<char> &data, std::mt19937 &random)
{
    auto number = [&random](size_t max) { return std::uniform_int_distribution<size_t>(0, max)(random); };
    if (number(9) == 0)
        data.resize(number(data.size()));
    if (data.size() < 16)
        return;

    // The structure is at the beginning and at the end of the file, the sample data in the middle
    const int count = 1 + static_cast<int>(number(number(3) == 0 ? 40 : 4));
    for (int i = 0; i < count; i++)
    {
        const size_t range = number(5) == 0 ? data.size() : std::min<size_t>(data.size(), 1 << (6 + number(11)));
        size_t position = number(range - 1);
        if (number(1) == 0)
            position = data.size() - 1 - position;
        switch (number(4))
        {
        case 0:
            data[position] = static_cast<char>(number(255));
            break;
        case 1:
            data[position] = static_cast<char>(data[position] ^ (1 << number(7)));
            break;
        case 2: {
            // Remarkable number
            static const uint32_t VALUES[] = { 0, 1, 2, 0x7F, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF };
            const uint32_t value = VALUES[number(11)];
            const size_t size = number(1) == 0 ? 2 : 4;
            position = std::min(position & ~static_cast<size_t>(1), data.size() - 4);
            memcpy(&data[position], &value, size);
            break;
        }
        case 3: {
            // Part copied elsewhere
            const size_t size = std::min(number(64), data.size() - position);
            memmove(&data[number(data.size() - size)], &data[position], size);
            break;
        }
        default: {
            // Bytes inserted or removed
            const size_t size = std::min<size_t>(1 + number(20), data.size() - position);
            if (number(1) == 0)
                data.erase(data.begin() + static_cast<std::ptrdiff_t>(position), data.begin() + static_cast<std::ptrdiff_t>(position + size));
            else
                data.insert(data.begin() + static_cast<std::ptrdiff_t>(position), size, static_cast<char>(number(255)));
            break;
        }
        }
        if (data.size() < 16)
            return;
    }
}

int main(int argc, char ** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "Usage: %s <seconds> <seed> <soundfont> [<soundfont>...]\n", argv[0]);
        return 2;
    }
    SynthCore::prepareTables();
    const int duration = atoi(argv[1]);
    std::mt19937 random(static_cast<uint32_t>(atoi(argv[2])));
    std::vector<std::vector<char>> files;
    for (int i = 3; i < argc; i++)
    {
        std::ifstream file(argv[i], std::ios::binary);
        files.emplace_back(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }

    const std::string path = std::string("fuzz_") + argv[2] + ".bin";
    const auto start = std::chrono::steady_clock::now();
    int count = 0, readCount = 0, invalidCount = 0;
    do
    {
        std::vector<char> data = files[static_cast<size_t>(count) % files.size()];
        if (duration > 0)
        {
            mutate(data, random);
            std::ofstream(path, std::ios::binary).write(data.data(), static_cast<std::streamsize>(data.size()));
        }
        std::string error;
        std::shared_ptr<SynthSoundfontFile> soundfont(SynthSoundfontFile::load(data.data(), data.size(), error));
        if (soundfont != nullptr)
        {
            readCount++;
            if (!play(soundfont))
            {
                invalidCount++;
                std::ofstream(path + ".invalid", std::ios::binary).write(data.data(), static_cast<std::streamsize>(data.size()));
            }
        }
        count++;
    } while (std::chrono::steady_clock::now() - start < std::chrono::seconds(duration));

    printf("%d files, %d of them read, %d giving invalid values\n", count, readCount, invalidCount);
    printf("%s\n", invalidCount == 0 ? "OK" : "FAILED");
    if (invalidCount == 0 && duration > 0)
        remove(path.c_str());
    return invalidCount == 0 ? 0 : 1;
}
