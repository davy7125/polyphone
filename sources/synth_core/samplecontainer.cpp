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

#include "samplecontainer.h"
#include "flacdecoder.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <vector>
#include <vorbis/vorbisfile.h>

static uint32_t getU16(const uint8_t * data)
{
    return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8);
}

static uint32_t getU32(const uint8_t * data)
{
    return getU16(data) | (getU16(data + 2) << 16);
}

/// Information

// Chunks "fmt " and "data" of a WAV file (the first of each), false if one of them is missing
static bool findWavData(Sf2Reader::Source &source, uint64_t position, uint32_t size, Sf2Reader::ContainerInfo &info,
                        uint32_t &dataOffset, uint32_t &dataSize)
{
    bool hasFormat = false, hasData = false;
    uint64_t offset = 12; // After "RIFF", its size (ignored) and "WAVE"
    while (offset + 8 <= size && !(hasFormat && hasData))
    {
        uint8_t header[8];
        if (!source.readAt(position + offset, header, 8))
            return false;
        offset += 8;
        const uint32_t chunkSize = getU32(header + 4);
        if (memcmp(header, "fmt ", 4) == 0 && !hasFormat)
        {
            uint8_t format[26];
            const uint32_t readSize = std::min<uint32_t>(chunkSize, 26);
            if (readSize < 16 || offset + readSize > size || !source.readAt(position + offset, format, readSize))
                return false;
            uint32_t tag = getU16(format);
            if (tag == 0xFFFE && readSize == 26) // WAVE_FORMAT_EXTENSIBLE: the format is the beginning of "SubFormat"
                tag = getU16(format + 24);
            info.channels = static_cast<uint16_t>(getU16(format + 2));
            info.sampleRate = getU32(format + 4);
            info.bits = static_cast<uint16_t>(getU16(format + 14));
            info.isFloat = (tag == 3);
            info.isDecodable = (tag == 1 && (info.bits == 8 || info.bits == 16 || info.bits == 24)) || (tag == 3 && info.bits == 32);
            hasFormat = true;
        }
        else if (memcmp(header, "data", 4) == 0 && !hasData)
        {
            // Until the end of the container at most (the size is unknown in a file written as a stream)
            dataOffset = static_cast<uint32_t>(offset);
            dataSize = static_cast<uint32_t>(std::min<uint64_t>(chunkSize, size - offset));
            hasData = true;
        }
        offset += static_cast<uint64_t>(chunkSize) + chunkSize % 2;
    }
    return hasFormat && hasData;
}

Sf2Reader::ContainerInfo SampleContainer::readInfo(Sf2Reader::Source &source, uint64_t position, uint32_t size)
{
    Sf2Reader::ContainerInfo info;
    info.type = Sf2Reader::CONTAINER_UNKNOWN;
    uint8_t data[64];
    const uint32_t readSize = std::min<uint32_t>(size, sizeof(data));
    if (readSize < 12 || !source.readAt(position, data, readSize))
        return info;

    if (memcmp(data, "RIFF", 4) == 0 && memcmp(data + 8, "WAVE", 4) == 0)
    {
        info.type = Sf2Reader::CONTAINER_WAV;
        uint32_t dataOffset, dataSize;
        if (!findWavData(source, position, size, info, dataOffset, dataSize))
            info.isDecodable = false;
    }
    else if (memcmp(data, "OggS", 4) == 0)
    {
        // First page: 27 bytes, the sizes of its segments, then the identification header of the stream
        const uint32_t start = readSize < 27 ? readSize : 27 + data[26];
        if (start + 16 <= readSize && memcmp(data + start, "\x01vorbis", 7) == 0)
        {
            info.type = Sf2Reader::CONTAINER_VORBIS;
            info.channels = data[start + 11];
            info.sampleRate = getU32(data + start + 12);
            info.isDecodable = true;
        }
    }
    else if (memcmp(data, "fLaC", 4) == 0)
    {
        info.type = Sf2Reader::CONTAINER_FLAC;
        FlacDecoder::StreamInfo stream;
        if (FlacDecoder::readInfo(data, readSize, stream))
        {
            info.channels = stream.channels;
            info.sampleRate = stream.sampleRate;
            info.bits = stream.bits;
            info.isDecodable = true;
        }
    }
    return info;
}

/// Decoding

namespace
{
// Values being decoded, in an array allocated for the length of the sample
struct Output
{
    Output(uint32_t length, bool has24Bits) :
        data16(new int16_t[std::max<uint32_t>(length, 1)]),
        data24(has24Bits ? new uint8_t[std::max<uint32_t>(length, 1)] : nullptr)
    {}

    void set24(uint32_t index, int32_t value)
    {
        data16[index] = static_cast<int16_t>(value >> 8);
        data24[index] = static_cast<uint8_t>(value & 0xFF);
    }

    std::unique_ptr<int16_t[]> data16;
    std::unique_ptr<uint8_t[]> data24;
};

struct MemoryFile
{
    const char * data;
    size_t size;
    size_t position;
};
}

static size_t readMemory(void * pointer, size_t size, size_t count, void * source)
{
    MemoryFile * file = static_cast<MemoryFile *>(source);
    const size_t length = std::min(size * count, file->size - file->position);
    if (length > 0)
        memcpy(pointer, file->data + file->position, length);
    file->position += length;
    return size == 0 ? 0 : length / size;
}

static int seekMemory(void * source, ogg_int64_t offset, int whence)
{
    MemoryFile * file = static_cast<MemoryFile *>(source);
    ogg_int64_t position = offset;
    if (whence == SEEK_CUR)
        position += static_cast<ogg_int64_t>(file->position);
    else if (whence == SEEK_END)
        position += static_cast<ogg_int64_t>(file->size);
    if (position < 0 || position > static_cast<ogg_int64_t>(file->size))
        return -1;
    file->position = static_cast<size_t>(position);
    return 0;
}

static long tellMemory(void * source)
{
    return static_cast<long>(static_cast<MemoryFile *>(source)->position);
}

// Values of an Ogg Vorbis stream having one channel, maxLength at most
static bool decodeVorbis(const char * data, uint32_t size, uint32_t maxLength, std::vector<float> &values)
{
    MemoryFile memory = { data, size, 0 };
    ov_callbacks callbacks = { readMemory, seekMemory, nullptr, tellMemory };
    OggVorbis_File file;
    if (ov_open_callbacks(&memory, &file, nullptr, 0, callbacks) != 0)
        return false;

    bool isValid = true;
    int stream = -1;
    while (values.size() < maxLength)
    {
        float ** channels;
        const int wanted = static_cast<int>(std::min<size_t>(4096, maxLength - values.size()));
        const long count = ov_read_float(&file, &channels, wanted, &stream);
        if (count == OV_HOLE)
            continue; // Data missing in the stream: what follows is still decoded
        if (count <= 0)
            break;
        if (ov_info(&file, stream)->channels != 1)
        {
            isValid = false;
            break;
        }
        values.insert(values.end(), channels[0], channels[0] + count);
    }
    ov_clear(&file);
    return isValid;
}

// Largest absolute value, the ones that are not finite being replaced by 0
static float cleanValues(std::vector<float> &values)
{
    float peak = 0.0f;
    for (float &value : values)
    {
        if (!std::isfinite(value))
            value = 0.0f;
        peak = std::max(peak, std::fabs(value));
    }
    return peak;
}

bool SampleContainer::decode(const char * data, uint32_t size, uint32_t &length, int16_t * &data16, uint8_t * &data24, float &scale)
{
    data16 = nullptr;
    data24 = nullptr;
    scale = 1.0f;
    if (data == nullptr)
        return false;
    Sf2Reader::MemorySource source(data, size);
    Sf2Reader::ContainerInfo info = readInfo(source, 0, size);
    if (!info.isPlayable())
        return false;

    // The number of values available limits the length, before allocating
    auto limitLength = [&length](uint64_t available) {
        length = static_cast<uint32_t>(std::min<uint64_t>(length, available + MAX_MISSING_LENGTH));
        return static_cast<uint32_t>(std::min<uint64_t>(length, available));
    };

    try
    {
        uint32_t count = 0; // Number of values decoded
        std::unique_ptr<Output> output;
        switch (info.type)
        {
        case Sf2Reader::CONTAINER_WAV: {
            uint32_t dataOffset, dataSize;
            if (!findWavData(source, 0, size, info, dataOffset, dataSize))
                return false;
            const uint8_t * bytes = reinterpret_cast<const uint8_t *>(data) + dataOffset;
            count = limitLength(dataSize / (info.bits / 8));
            output.reset(new Output(length, info.bits > 16));
            switch (info.bits)
            {
            case 8:
                for (uint32_t i = 0; i < count; i++)
                    output->data16[i] = static_cast<int16_t>((static_cast<int>(bytes[i]) - 128) * 256);
                break;
            case 16:
                for (uint32_t i = 0; i < count; i++)
                    output->data16[i] = static_cast<int16_t>(getU16(bytes + 2 * static_cast<size_t>(i)));
                break;
            case 24:
                for (uint32_t i = 0; i < count; i++)
                {
                    const uint8_t * value = bytes + 3 * static_cast<size_t>(i);
                    output->data24[i] = value[0];
                    output->data16[i] = static_cast<int16_t>(getU16(value + 1));
                }
                break;
            default: {
                std::vector<float> values(count);
                for (uint32_t i = 0; i < count; i++)
                {
                    const uint32_t bits = getU32(bytes + 4 * static_cast<size_t>(i));
                    memcpy(&values[i], &bits, 4);
                }
                scale = std::max(1.0f, cleanValues(values));
                for (uint32_t i = 0; i < count; i++)
                    output->set24(i, static_cast<int32_t>(std::min(8388607L, std::lrint(static_cast<double>(values[i]) / scale * 8388608.0))));
            }
            }
        }
            break;
        case Sf2Reader::CONTAINER_VORBIS: {
            // 16 bits, as for the sf3 files (the compression loses more)
            std::vector<float> values;
            if (!decodeVorbis(data, size, length, values))
                return false;
            count = limitLength(values.size());
            output.reset(new Output(length, false));
            const float peak = cleanValues(values);
            if (peak > 1.0f)
                scale = peak;
            for (uint32_t i = 0; i < count; i++)
                output->data16[i] = static_cast<int16_t>(std::max(-32768L, std::min(32767L, std::lrint(static_cast<double>(
                    (scale == 1.0f ? values[i] : values[i] / scale) * 32768.0f)))));
        }
            break;
        case Sf2Reader::CONTAINER_FLAC: {
            // The number of values is not always written in the stream: they are decoded first
            std::vector<int32_t> values;
            FlacDecoder::decode(reinterpret_cast<const uint8_t *>(data), size, length, [&values](const int32_t * block, uint32_t blockSize) {
                values.insert(values.end(), block, block + blockSize);
            });
            if (values.empty() && length > 0)
                return false;
            count = limitLength(values.size());
            output.reset(new Output(length, info.bits > 16));
            const int shift = (info.bits > 16 ? 24 : 16) - info.bits;
            for (uint32_t i = 0; i < count; i++)
            {
                if (info.bits > 24) // Rounded to 24 bits
                    output->set24(i, static_cast<int32_t>(std::min<int64_t>(8388607, (static_cast<int64_t>(values[i]) + (1LL << (-shift - 1))) >> -shift)));
                else if (info.bits > 16)
                    output->set24(i, static_cast<int32_t>(static_cast<uint32_t>(values[i]) << shift));
                else
                    output->data16[i] = static_cast<int16_t>(static_cast<uint32_t>(values[i]) << shift);
            }
        }
            break;
        default:
            return false;
        }

        // Missing values
        std::fill(output->data16.get() + count, output->data16.get() + length, static_cast<int16_t>(0));
        if (output->data24 != nullptr)
            std::fill(output->data24.get() + count, output->data24.get() + length, static_cast<uint8_t>(0));
        data16 = output->data16.release();
        data24 = output->data24.release();
    }
    catch (const std::bad_alloc &)
    {
        scale = 1.0f;
        return false;
    }
    return true;
}
