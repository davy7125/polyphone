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

// Native driver of the web player: plays a case of tests/web_player/cases with the API of the web player
// (sources/web_player/webplayer.h), making the calls that the worklet makes in a browser, block after block, and writes a
// stereo 32-bit float wav file, to compare with the rendering of the WebAssembly module (node_driver.mjs).
// Usage: web_player_native <case> <soundfont directory> <output wav> <bytes per block> <compressed bytes per block>
// The bytes read per block are the constants of the worklet. With 0, a file is read at once (pp_load) and the duration of
// each reading is printed.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "webplayer.h"

static const uint32_t BLOCK_FRAMES = 128; // Size of the blocks of an AudioWorklet

struct Event
{
    std::string command;
    std::vector<std::string> arguments;
};

static bool readFile(const std::string &path, std::vector<char> &content)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
        return false;
    content.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    return true;
}

static bool writeWav(const std::string &path, uint32_t sampleRate, const std::vector<float> &interleaved)
{
    std::ofstream stream(path, std::ios::binary);
    if (!stream)
        return false;
    auto u32 = [&stream](uint32_t value) { stream.write(reinterpret_cast<const char *>(&value), 4); };
    auto u16 = [&stream](uint16_t value) { stream.write(reinterpret_cast<const char *>(&value), 2); };
    uint32_t dataSize = static_cast<uint32_t>(interleaved.size() * 4);
    stream.write("RIFF", 4);
    u32(36 + dataSize);
    stream.write("WAVEfmt ", 8);
    u32(16);
    u16(3); // Float
    u16(2);
    u32(sampleRate);
    u32(sampleRate * 8);
    u16(8);
    u16(32);
    stream.write("data", 4);
    u32(dataSize);
    stream.write(reinterpret_cast<const char *>(interleaved.data()), dataSize); // Little-endian machine
    return static_cast<bool>(stream);
}

int main(int argc, char * argv[])
{
    if (argc != 6)
    {
        std::cerr << "Usage: " << argv[0] << " <case> <soundfont directory> <output wav> <bytes per block> "
                  << "<compressed bytes per block>" << std::endl;
        return 1;
    }
    std::string soundfontDirectory = argv[2];
    uint32_t bytesPerBlock = static_cast<uint32_t>(std::strtoul(argv[4], nullptr, 10));
    uint32_t compressedBytesPerBlock = static_cast<uint32_t>(std::strtoul(argv[5], nullptr, 10));
    bool isProgressive = bytesPerBlock > 0;

    // Settings and events by block
    std::ifstream caseStream(argv[1]);
    if (!caseStream)
    {
        std::cerr << "cannot read " << argv[1] << std::endl;
        return 1;
    }
    uint32_t sampleRate = 48000;
    uint32_t blockCount = 0;
    bool isRealTime = false;
    std::multimap<uint32_t, Event> events;
    std::string line;
    while (std::getline(caseStream, line))
    {
        line = line.substr(0, line.find('#'));
        std::istringstream words(line);
        std::string first;
        if (!(words >> first))
            continue;
        if (first == "samplerate")
            words >> sampleRate;
        else if (first == "blocks")
            words >> blockCount;
        else if (first == "realtime")
            words >> isRealTime;
        else
        {
            Event event;
            words >> event.command;
            std::string argument;
            while (words >> argument)
                event.arguments.push_back(argument);
            events.emplace(static_cast<uint32_t>(std::stoul(first)), event);
        }
    }

    if (!pp_init(sampleRate))
    {
        std::cerr << "pp_init failed" << std::endl;
        return 2;
    }
    pp_set_real_time(isRealTime ? 1 : 0);

    std::vector<float> output;
    output.reserve(static_cast<size_t>(blockCount) * BLOCK_FRAMES * 2);
    bool isLoading = false;
    for (uint32_t block = 0; block < blockCount; block++)
    {
        // Messages received before the block, in their order
        auto range = events.equal_range(block);
        for (auto it = range.first; it != range.second; ++it)
        {
            const Event &event = it->second;
            if (event.command == "load")
            {
                std::vector<char> content;
                if (!readFile(soundfontDirectory + "/" + event.arguments.at(0), content))
                {
                    std::cerr << "cannot read " << event.arguments.at(0) << std::endl;
                    return 1;
                }
                char * data = static_cast<char *>(pp_malloc(static_cast<uint32_t>(content.size())));
                memcpy(data, content.data(), content.size());
                auto start = std::chrono::steady_clock::now();
                const char * error = isProgressive ? pp_open(data, static_cast<uint32_t>(content.size())) :
                                                     pp_load(data, static_cast<uint32_t>(content.size()));
                double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
                if (error != nullptr)
                {
                    std::cerr << "load error: " << error << std::endl;
                    isLoading = false;
                    continue;
                }
                if (isProgressive)
                    isLoading = pp_load_next(bytesPerBlock, compressedBytesPerBlock) < 1.0f;
                else
                    std::cout << "load " << event.arguments.at(0) << ": " << ms << " ms" << std::endl;
            }
            else if (event.command == "on")
                pp_note_on(std::stoi(event.arguments.at(0)), std::stoi(event.arguments.at(1)));
            else if (event.command == "off")
                pp_note_off(std::stoi(event.arguments.at(0)));
            else if (event.command == "alloff")
                pp_all_notes_off();
            else if (event.command == "gain")
                pp_set_gain(std::stof(event.arguments.at(0)));
        }

        // Block of the worklet: the next samples of a file loading, then the audio
        if (isLoading)
            isLoading = pp_load_next(bytesPerBlock, compressedBytesPerBlock) < 1.0f;
        pp_render(BLOCK_FRAMES);
        const float * left = pp_get_left();
        const float * right = pp_get_right();
        for (uint32_t i = 0; i < BLOCK_FRAMES; i++)
        {
            output.push_back(left[i]);
            output.push_back(right[i]);
        }
    }

    if (!writeWav(argv[3], sampleRate, output))
    {
        std::cerr << "cannot write " << argv[3] << std::endl;
        return 1;
    }
    return 0;
}
