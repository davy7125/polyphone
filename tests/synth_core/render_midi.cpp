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

// Play a MIDI file with a soundfont, with the synth core alone (no Qt), and write a stereo 32-bit float wav file at 48 kHz, for
// tests/sfe/run_tests.py.
// Usage: render_midi <MIDI file> <soundfont> <wav file> [effects]

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>
#include "midiprocessor.h"
#include "synthchannels.h"
#include "synthcore.h"
#include "synthsoundfontfile.h"
#include "synthsoundfontset.h"

static const uint32_t SAMPLE_RATE = 48000;
static const uint32_t BLOCK_SIZE = 64;

struct Event
{
    uint64_t tick;
    double time;
    int port;
    std::vector<unsigned char> message; // Status byte included, or the tempo (0xFF and its 3 bytes)
};

static bool readMidiFile(const std::string &path, std::vector<Event> &events)
{
    std::ifstream file(path, std::ios::binary);
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (data.size() < 14 || memcmp(data.data(), "MThd", 4) != 0)
        return false;
    const double ticksPerQuarter = (data[12] << 8) | data[13];

    size_t position = 14;
    while (position + 8 <= data.size())
    {
        const size_t size = (static_cast<size_t>(data[position + 4]) << 24) | (data[position + 5] << 16) | (data[position + 6] << 8) | data[position + 7];
        const size_t end = std::min(data.size(), position + 8 + size);
        size_t p = position + 8;
        position = end;
        uint64_t tick = 0;
        unsigned char status = 0;
        int port = 0;
        auto readLength = [&data, &p, end]() {
            uint32_t value = 0;
            while (p < end)
            {
                const unsigned char byte = data[p++];
                value = (value << 7) | (byte & 0x7F);
                if (!(byte & 0x80))
                    break;
            }
            return value;
        };
        while (p < end)
        {
            tick += readLength();
            if (p >= end)
                break;
            if (data[p] == 0xFF)
            {
                const unsigned char type = data[p + 1];
                p += 2;
                const size_t length = readLength();
                if (type == 0x51 && length == 3)
                    events.push_back({ tick, 0, 0, { 0xFF, data[p], data[p + 1], data[p + 2] } });
                else if (type == 0x21 && length == 1)
                    port = data[p];
                p += length;
            }
            else if (data[p] == 0xF0)
            {
                p++;
                const size_t length = std::min<size_t>(readLength(), end - p);
                std::vector<unsigned char> message(1, 0xF0);
                message.insert(message.end(), data.begin() + static_cast<std::ptrdiff_t>(p), data.begin() + static_cast<std::ptrdiff_t>(p + length));
                events.push_back({ tick, 0, port, message });
                p += length;
            }
            else
            {
                if (data[p] & 0x80)
                    status = data[p++];
                const size_t count = ((status & 0xF0) == 0xC0 || (status & 0xF0) == 0xD0) ? 1 : 2;
                if (p + count > end)
                    break;
                std::vector<unsigned char> message(1, status);
                message.insert(message.end(), data.begin() + static_cast<std::ptrdiff_t>(p), data.begin() + static_cast<std::ptrdiff_t>(p + count));
                events.push_back({ tick, 0, port, message });
                p += count;
            }
        }
    }

    // Times in seconds
    std::stable_sort(events.begin(), events.end(), [](const Event &a, const Event &b) { return a.tick < b.tick; });
    double time = 0, secondsPerTick = 0.5 / ticksPerQuarter;
    uint64_t tick = 0;
    for (Event &event : events)
    {
        time += static_cast<double>(event.tick - tick) * secondsPerTick;
        tick = event.tick;
        event.time = time;
        if (event.message[0] == 0xFF)
            secondsPerTick = ((event.message[1] << 16) | (event.message[2] << 8) | event.message[3]) / 1000000.0 / ticksPerQuarter;
    }
    return !events.empty();
}

// Values of two groups of 16 channels (MIDI ports)
class MidiValues: public IMidiValues
{
public:
    MidiValues(MidiProcessor * first, MidiProcessor * second) : _processors{ first, second } {}
    int getControllerValue(int channel, int number) override { return get(channel)->getControllerValue(channel % 16, number); }
    float getBendValue(int channel) override { return get(channel)->getBendValue(channel % 16); }
    float getBendSensitivityValue(int channel) override { return get(channel)->getBendSensitivityValue(channel % 16); }
    int getModulationDepthRange(int channel) override { return get(channel)->getModulationDepthRange(channel % 16); }
    int getGeneratorOffset(int channel, int generator) override { return get(channel)->getGeneratorOffset(channel % 16, generator); }
    MidiMode getMidiMode() override { return _processors[0]->getMidiMode(); }
    int getMonoPressure(int channel) override { return get(channel)->getMonoPressure(channel % 16); }
    int getPolyPressure(int channel, int key) override { return get(channel)->getPolyPressure(channel % 16, key); }
    int getNoteOffVelocity(int channel, int key) override { return get(channel)->getNoteOffVelocity(channel % 16, key); }

private:
    MidiProcessor * get(int channel) { return _processors[channel / 16]; }
    MidiProcessor * _processors[2];
};

int main(int argc, char ** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "Usage: %s <MIDI file> <soundfont> <wav file> [effects]\n", argv[0]);
        return 2;
    }
    std::vector<Event> events;
    if (!readMidiFile(argv[1], events))
    {
        fprintf(stderr, "Cannot read the MIDI file\n");
        return 2;
    }
    std::string error;
    std::shared_ptr<SynthSoundfontFile> soundfont(SynthSoundfontFile::load(std::filesystem::path(argv[2]), error));
    if (soundfont == nullptr)
    {
        fprintf(stderr, "Couldn't load file: %s\n", error.c_str());
        return 3;
    }

    SynthCore::prepareTables();
    SynthSoundfontSet soundfonts;
    SynthCore core(&soundfonts);
    MidiProcessor processors[2];
    SynthChannels firstChannels(&core, &soundfonts), secondChannels(&core, &soundfonts, 16);
    processors[0].setListener(&firstChannels);
    processors[1].setListener(&secondChannels);
    processors[1].setChannelGroup(1);
    MidiValues midiValues(&processors[0], &processors[1]);
    core.setMidiValues(&midiValues);
    SynthCoreConfig configuration;
    if (argc > 4)
    {
        configuration.revLevel = 50;
        configuration.choLevel = 50;
    }
    core.configure(configuration);
    core.setSampleRate(SAMPLE_RATE);
    core.setMaxBlockSize(BLOCK_SIZE);
    core.setRealTime(false);
    const int index = soundfonts.add(soundfont);
    for (int channel = 0; channel < 16; channel++)
    {
        firstChannels.setChannel(channel, index, -1);
        secondChannels.setChannel(channel, index, -1);
    }

    // One second after the last event
    const uint64_t length = static_cast<uint64_t>((events.back().time + 1.0) * SAMPLE_RATE);
    std::vector<float> data;
    std::vector<float> dataL(BLOCK_SIZE), dataR(BLOCK_SIZE);
    size_t next = 0;
    for (uint64_t frame = 0; frame < length; frame += BLOCK_SIZE)
    {
        for (; next < events.size() && events[next].time * SAMPLE_RATE <= static_cast<double>(frame) + 0.5; next++)
        {
            const Event &event = events[next];
            if (event.message[0] == 0xFF)
                continue;

            // The system exclusive messages are for both groups of channels
            for (int group = 0; group < 2; group++)
                if (event.message[0] == 0xF0 || event.port % 2 == group)
                    processors[group].processMidiMessage(event.message.data(), event.message.size(), false);
        }
        core.render(dataL.data(), dataR.data(), BLOCK_SIZE);
        for (uint32_t i = 0; i < BLOCK_SIZE; i++)
        {
            data.push_back(dataL[i]);
            data.push_back(dataR[i]);
        }
    }

    std::ofstream file(argv[3], std::ios::binary);
    auto writeNumber = [&file](uint32_t value, int size) { file.write(reinterpret_cast<const char *>(&value), size); }; // Little endian
    const uint32_t dataSize = static_cast<uint32_t>(data.size() * sizeof(float));
    file.write("RIFF", 4);
    writeNumber(36 + dataSize, 4);
    file.write("WAVEfmt ", 8);
    writeNumber(16, 4);
    writeNumber(3, 2);
    writeNumber(2, 2);
    writeNumber(SAMPLE_RATE, 4);
    writeNumber(SAMPLE_RATE * 8, 4);
    writeNumber(8, 2);
    writeNumber(32, 2);
    file.write("data", 4);
    writeNumber(dataSize, 4);
    file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(dataSize));
    return file ? 0 : 4;
}
