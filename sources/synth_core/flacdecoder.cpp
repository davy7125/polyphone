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

#include "flacdecoder.h"
#include <algorithm>
#include <cstring>
#include <vector>

/// Checksums

// Table of a CRC with its polynomial aligned on the most significant bits
static const uint16_t * getCrc16Table()
{
    static const std::vector<uint16_t> table = [] {
        std::vector<uint16_t> values(256);
        for (int i = 0; i < 256; i++)
        {
            uint32_t crc = static_cast<uint32_t>(i) << 8;
            for (int bit = 0; bit < 8; bit++)
                crc = (crc & 0x8000) ? (crc << 1) ^ 0x8005 : crc << 1;
            values[static_cast<size_t>(i)] = static_cast<uint16_t>(crc);
        }
        return values;
    }();
    return table.data();
}

static uint16_t getCrc16(const uint8_t * data, size_t size)
{
    const uint16_t * table = getCrc16Table();
    uint16_t crc = 0;
    for (size_t i = 0; i < size; i++)
        crc = static_cast<uint16_t>((crc << 8) ^ table[(crc >> 8) ^ data[i]]);
    return crc;
}

static uint8_t getCrc8(const uint8_t * data, size_t size)
{
    uint8_t crc = 0;
    for (size_t i = 0; i < size; i++)
    {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            crc = static_cast<uint8_t>((crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1);
    }
    return crc;
}

/// Bits

namespace
{
// Reading of bits, the most significant first. After the end of the data, the bits are 0 and hasFailed is true.
class BitReader
{
public:
    BitReader(const uint8_t * data, size_t size) : _data(data), _size(size), _position(0), _cache(0), _cacheBits(0), _failed(false) {}

    bool hasFailed() const { return _failed; }

    uint32_t read(int count) // From 0 to 32 bits
    {
        if (count == 0)
            return 0;
        fill();
        if (_cacheBits < count)
        {
            _failed = true;
            return 0;
        }
        uint32_t value = static_cast<uint32_t>(_cache >> (64 - count));
        _cache <<= count;
        _cacheBits -= count;
        return value;
    }

    int64_t readSigned(int count) // From 1 to 33 bits
    {
        uint64_t value = count > 32 ? (static_cast<uint64_t>(read(count - 32)) << 32) | read(32) : read(count);
        uint64_t sign = 1ULL << (count - 1);
        return static_cast<int64_t>((value ^ sign)) - static_cast<int64_t>(sign);
    }

    // Number of bits 0 before a bit 1
    uint32_t readUnary()
    {
        uint32_t count = 0;
        for (;;)
        {
            fill();
            if (_cacheBits == 0)
            {
                _failed = true;
                return 0;
            }
            if (_cache == 0)
            {
                count += static_cast<uint32_t>(_cacheBits);
                _cacheBits = 0;
                continue;
            }
            int zeros = 0;
            uint64_t cache = _cache;
            while ((cache & 0xFF00000000000000ULL) == 0)
            {
                cache <<= 8;
                zeros += 8;
            }
            while ((cache & 0x8000000000000000ULL) == 0)
            {
                cache <<= 1;
                zeros++;
            }
            count += static_cast<uint32_t>(zeros);
            _cache = (zeros == 63) ? 0 : _cache << (zeros + 1);
            _cacheBits -= zeros + 1;
            return count;
        }
    }

    // Byte where the next bits are, the unread bits of the current byte being skipped
    size_t alignToByte()
    {
        int extra = _cacheBits % 8;
        _cache <<= extra;
        _cacheBits -= extra;
        return _position - static_cast<size_t>(_cacheBits / 8);
    }

private:
    void fill()
    {
        while (_cacheBits <= 56 && _position < _size)
        {
            _cache |= static_cast<uint64_t>(_data[_position++]) << (56 - _cacheBits);
            _cacheBits += 8;
        }
    }

    const uint8_t * _data;
    size_t _size;
    size_t _position;
    uint64_t _cache; // Next bits, aligned on the most significant ones, the others being 0
    int _cacheBits;
    bool _failed;
};
}

/// Stream

bool FlacDecoder::readInfo(const uint8_t * data, size_t size, StreamInfo &info)
{
    // Marker, then the header of the first metadata block, which is always STREAMINFO
    if (size < INFO_SIZE || memcmp(data, "fLaC", 4) != 0 || (data[4] & 0x7F) != 0)
        return false;
    const uint8_t * block = data + 8;
    info.sampleRate = (static_cast<uint32_t>(block[10]) << 12) | (static_cast<uint32_t>(block[11]) << 4) | (block[12] >> 4);
    info.channels = static_cast<uint16_t>(((block[12] >> 1) & 0x07) + 1);
    info.bits = static_cast<uint16_t>((((block[12] & 0x01) << 4) | (block[13] >> 4)) + 1);
    info.length = (static_cast<uint64_t>(block[13] & 0x0F) << 32) | (static_cast<uint64_t>(block[14]) << 24) |
                  (static_cast<uint64_t>(block[15]) << 16) | (static_cast<uint64_t>(block[16]) << 8) | block[17];
    return info.bits >= 4;
}

// Residual of a subframe, after its warm-up values
static bool readResidual(BitReader &reader, uint32_t blockSize, uint32_t order, int64_t * values)
{
    uint32_t method = reader.read(2);
    if (method > 1)
        return false;
    const int parameterBits = (method == 0 ? 4 : 5);
    const uint32_t escape = (method == 0 ? 15 : 31);
    const uint32_t partitionOrder = reader.read(4);
    const uint32_t partitionSize = blockSize >> partitionOrder;
    if ((partitionSize << partitionOrder) != blockSize || partitionSize < order)
        return false;

    uint32_t position = order;
    for (uint32_t partition = 0; partition < (1U << partitionOrder); partition++)
    {
        const uint32_t end = (partition + 1) * partitionSize;
        const uint32_t parameter = reader.read(parameterBits);
        if (parameter == escape)
        {
            // Values not coded
            const int bits = static_cast<int>(reader.read(5));
            for (; position < end; position++)
                values[position] = bits == 0 ? 0 : reader.readSigned(bits);
        }
        else
        {
            for (; position < end; position++)
            {
                uint64_t value = (static_cast<uint64_t>(reader.readUnary()) << parameter) | reader.read(static_cast<int>(parameter));
                values[position] = static_cast<int64_t>(value >> 1) ^ -static_cast<int64_t>(value & 1);
            }
        }
        if (reader.hasFailed())
            return false;
    }
    return true;
}

static bool readSubframe(BitReader &reader, uint32_t blockSize, int bits, int64_t * values)
{
    if (reader.read(1) != 0)
        return false;
    const uint32_t type = reader.read(6);

    // Least significant bits that are always 0
    int wastedBits = 0;
    if (reader.read(1) != 0)
    {
        wastedBits = static_cast<int>(reader.readUnary()) + 1;
        if (wastedBits >= bits)
            return false;
        bits -= wastedBits;
    }

    if (type == 0)
    {
        const int64_t value = reader.readSigned(bits);
        for (uint32_t i = 0; i < blockSize; i++)
            values[i] = value;
    }
    else if (type == 1)
    {
        for (uint32_t i = 0; i < blockSize; i++)
            values[i] = reader.readSigned(bits);
    }
    else if (type >= 8 && type <= 12)
    {
        // Fixed predictors
        const uint32_t order = type - 8;
        if (order > blockSize)
            return false;
        for (uint32_t i = 0; i < order; i++)
            values[i] = reader.readSigned(bits);
        if (!readResidual(reader, blockSize, order, values))
            return false;

        // The arithmetic is done modulo 2^64: corrupted data can overflow
        uint64_t * v = reinterpret_cast<uint64_t *>(values);
        switch (order)
        {
        case 1:
            for (uint32_t i = 1; i < blockSize; i++)
                v[i] += v[i - 1];
            break;
        case 2:
            for (uint32_t i = 2; i < blockSize; i++)
                v[i] += 2 * v[i - 1] - v[i - 2];
            break;
        case 3:
            for (uint32_t i = 3; i < blockSize; i++)
                v[i] += 3 * v[i - 1] - 3 * v[i - 2] + v[i - 3];
            break;
        case 4:
            for (uint32_t i = 4; i < blockSize; i++)
                v[i] += 4 * v[i - 1] - 6 * v[i - 2] + 4 * v[i - 3] - v[i - 4];
            break;
        default:
            break;
        }
    }
    else if (type >= 32)
    {
        // Linear predictor
        const uint32_t order = type - 31;
        if (order > blockSize)
            return false;
        for (uint32_t i = 0; i < order; i++)
            values[i] = reader.readSigned(bits);
        const uint32_t precision = reader.read(4) + 1;
        if (precision == 16)
            return false;
        const int64_t shift = reader.readSigned(5);
        if (shift < 0)
            return false;
        int64_t coefficients[32];
        for (uint32_t i = 0; i < order; i++)
            coefficients[i] = reader.readSigned(static_cast<int>(precision));
        if (!readResidual(reader, blockSize, order, values))
            return false;
        for (uint32_t i = order; i < blockSize; i++)
        {
            uint64_t sum = 0;
            for (uint32_t j = 0; j < order; j++)
                sum += static_cast<uint64_t>(coefficients[j]) * static_cast<uint64_t>(values[i - 1 - j]);
            values[i] = static_cast<int64_t>(static_cast<uint64_t>(values[i]) + static_cast<uint64_t>(static_cast<int64_t>(sum) >> shift));
        }
    }
    else
        return false; // Reserved

    if (wastedBits > 0)
        for (uint32_t i = 0; i < blockSize; i++)
            values[i] = static_cast<int64_t>(static_cast<uint64_t>(values[i]) << wastedBits);
    return !reader.hasFailed();
}

uint64_t FlacDecoder::decode(const uint8_t * data, size_t size, uint64_t maxLength,
                             const std::function<void(const int32_t *, uint32_t)> &output)
{
    StreamInfo info;
    if (!readInfo(data, size, info) || info.channels != 1)
        return 0;

    // Metadata blocks are skipped
    size_t position = 4;
    for (bool isLast = false; !isLast;)
    {
        if (size - position < 4)
            return 0;
        isLast = (data[position] & 0x80) != 0;
        const size_t blockSize = (static_cast<size_t>(data[position + 1]) << 16) | (static_cast<size_t>(data[position + 2]) << 8) |
                                 data[position + 3];
        position += 4;
        if (blockSize > size - position)
            return 0;
        position += blockSize;
    }

    std::vector<int64_t> values;
    std::vector<int32_t> block;
    uint64_t length = 0;
    while (length < maxLength && position < size)
    {
        BitReader reader(data + position, size - position);

        // Header of the frame
        if (reader.read(15) != 0x7FFC)
            break;
        reader.read(1); // Blocking strategy: only for the number of the frame, which is not used
        const uint32_t sizeCode = reader.read(4);
        const uint32_t rateCode = reader.read(4);
        const uint32_t channelCode = reader.read(4);
        const uint32_t bitsCode = reader.read(3);
        if (sizeCode == 0 || rateCode == 15 || channelCode != 0 || bitsCode == 3 || reader.read(1) != 0)
            break;

        // Number of the frame, coded as in UTF-8
        uint32_t first = reader.read(8);
        int extraBytes = 0;
        for (uint32_t mask = 0x80; (first & mask) != 0 && mask > 0; mask >>= 1)
            extraBytes++;
        if (extraBytes == 1 || extraBytes > 7)
            break;
        for (int i = 1; i < extraBytes; i++)
            reader.read(8);

        uint32_t blockSize;
        if (sizeCode == 1)
            blockSize = 192;
        else if (sizeCode <= 5)
            blockSize = 576U << (sizeCode - 2);
        else if (sizeCode == 6)
            blockSize = reader.read(8) + 1;
        else if (sizeCode == 7)
            blockSize = reader.read(16) + 1;
        else
            blockSize = 256U << (sizeCode - 8);
        if (rateCode == 12)
            reader.read(8);
        else if (rateCode == 13 || rateCode == 14)
            reader.read(16);
        static const int BITS[8] = { 0, 8, 12, 0, 16, 20, 24, 32 };
        const int bits = bitsCode == 0 ? info.bits : BITS[bitsCode];
        const size_t headerSize = reader.alignToByte();
        const uint32_t headerCrc = reader.read(8);
        if (reader.hasFailed() || bits != info.bits || getCrc8(data + position, headerSize) != headerCrc)
            break;

        // Values, then the checksum of the whole frame
        values.resize(blockSize);
        if (!readSubframe(reader, blockSize, bits, values.data()))
            break;
        const size_t frameSize = reader.alignToByte();
        const uint32_t crc = reader.read(16);
        if (reader.hasFailed() || getCrc16(data + position, frameSize) != crc)
            break;
        position += frameSize + 2;

        const uint32_t count = static_cast<uint32_t>(std::min<uint64_t>(blockSize, maxLength - length));
        block.resize(count);
        for (uint32_t i = 0; i < count; i++)
            block[i] = static_cast<int32_t>(values[i]);
        output(block.data(), count);
        length += count;
    }
    return length;
}
