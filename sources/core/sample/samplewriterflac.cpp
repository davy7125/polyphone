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
#include "samplewriterflac.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <sndfile.h>

namespace
{
struct MemoryFile
{
    QByteArray data;
    sf_count_t position = 0;
};
}

static sf_count_t getLength(void * userData)
{
    return static_cast<MemoryFile *>(userData)->data.size();
}

static sf_count_t seek(sf_count_t offset, int whence, void * userData)
{
    MemoryFile * file = static_cast<MemoryFile *>(userData);
    if (whence == SEEK_CUR)
        offset += file->position;
    else if (whence == SEEK_END)
        offset += file->data.size();
    file->position = qMax<sf_count_t>(0, offset);
    return file->position;
}

static sf_count_t read(void * pointer, sf_count_t count, void * userData)
{
    MemoryFile * file = static_cast<MemoryFile *>(userData);
    count = qMax<sf_count_t>(0, qMin<sf_count_t>(count, file->data.size() - file->position));
    memcpy(pointer, file->data.constData() + file->position, static_cast<size_t>(count));
    file->position += count;
    return count;
}

static sf_count_t write(const void * pointer, sf_count_t count, void * userData)
{
    MemoryFile * file = static_cast<MemoryFile *>(userData);
    if (file->position + count > file->data.size())
        file->data.resize(file->position + count);
    memcpy(file->data.data() + file->position, pointer, static_cast<size_t>(count));
    file->position += count;
    return count;
}

static sf_count_t tell(void * userData)
{
    return static_cast<MemoryFile *>(userData)->position;
}

QByteArray SampleWriterFlac::encode(const qint16 * data16, const quint8 * data24, quint32 length, quint32 sampleRate, bool is24Bits)
{
    SF_INFO info;
    memset(&info, 0, sizeof(SF_INFO));
    info.channels = 1;
    info.format = SF_FORMAT_FLAC | (is24Bits ? SF_FORMAT_PCM_24 : SF_FORMAT_PCM_16);

    // The encoder does not accept all sample rates. Another one can be written: in an SFe file, it is not used for playing
    const bool isRateValid = sampleRate > 0 && (sampleRate <= 65535 || (sampleRate <= 655350 && sampleRate % 10 == 0));
    info.samplerate = isRateValid ? static_cast<int>(sampleRate) : 48000;

    static SF_VIRTUAL_IO virtualIo = { getLength, seek, read, write, tell };
    MemoryFile output;
    SNDFILE * file = sf_open_virtual(&virtualIo, SFM_WRITE, &info, &output);
    if (file == nullptr)
        return QByteArray();

    // The stream of an empty sample would have no header: it has one value, that the length of the sample does not count
    const quint32 BLOCK_SIZE = 65536;
    const quint32 writtenLength = qMax<quint32>(1, length);
    if (length == 0)
        data16 = nullptr;
    bool isValid = true;
    const bool isCopied = (data16 != nullptr && data24 == nullptr && !is24Bits); // 16-bit values written as they are
    std::vector<int> block(isCopied ? 0 : qMin(writtenLength, BLOCK_SIZE), 0);
    for (quint32 i = 0; i < writtenLength && isValid; i += qMin(BLOCK_SIZE, writtenLength - i))
    {
        const quint32 count = qMin(BLOCK_SIZE, writtenLength - i);
        if (isCopied)
        {
            isValid = sf_write_short(file, data16 + i, count) == count;
            continue;
        }
        if (data16 != nullptr)
        {
            // Values of 32 bits whose 24 or 16 most significant bits are written, rounded to 16 bits after an edition
            for (quint32 j = 0; j < count; j++)
            {
                int value = data16[i + j] * 256 + (data24 == nullptr ? 0 : data24[i + j]);
                if (!is24Bits)
                    value = qMin((value + 128) >> 8, 32767) * 256;
                block[j] = value * 256;
            }
        }
        isValid = sf_write_int(file, block.data(), count) == count;
    }
    if (sf_close(file) != 0 || !isValid)
        return QByteArray();
    return output.data;
}
