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

#include "sf2sdtapart.h"
#include <QDataStream>
#include "sound.h"
#include "sampleutils.h"

const quint32 Sf2SdtaPart::BLOCK_SIZE = 1024;

Sf2SdtaPart::Sf2SdtaPart() :
    _isValid(false),
    _sdtaSize(0),
    _smplSize(0),
    _sm24Size(0),
    _sample24bits(false)
{

}

quint64 Sf2SdtaPart::prepareBeforeWritingData(bool isSf3, double qualityValue)
{
    _isSf3 = isSf3;

    // Constant strings
    memcpy(_LIST, "LIST", 4);
    memcpy(_sdta, "sdta", 4);

    // Sizes, the ones of the file being right up to 4 GB
    quint64 smplSize = 0;
    _sm24Size.value = 0;
    foreach (Sound * sound, _sounds)
    {
        // Nothing to write for a sample in a ROM
        if (sound->isRom())
            continue;

        if (_isSf3 && (qualityValue > 0 || sound->isVorbis()))
        {
            if (!sound->isVorbis())
            {
                // Compress data for knowing the size
                if (!compressSample(sound, qualityValue))
                    return 0;
            }

            // Read the compress size
            char * rawData;
            quint32 rawDataLength;
            sound->getRawData(rawData, rawDataLength);
            smplSize += rawDataLength;

            // Possible padding
            if (rawDataLength % 4 != 0)
            {
                int padNumber = 4 - (rawDataLength % 4);
                smplSize += padNumber;
            }
        }
        else
            smplSize += 2 * (static_cast<quint64>(sound->getUInt32(champ_dwLength)) + 46); // Extra '0' required by the format
    }
    _smplSize.value = static_cast<quint32>(smplSize);
    quint64 sdtaSize = smplSize + 12;

    if (_sample24bits && !isSf3)
    {
        _sm24Size.value = static_cast<quint32>(smplSize / 2);
        _sm24Size.value += (_sm24Size.value % 2); // Even size
        sdtaSize += _sm24Size.value + 8;
    }

    _sdtaSize.value = static_cast<quint32>(sdtaSize);
    return 8 + sdtaSize;
}

QDataStream & operator << (QDataStream &out, Sf2SdtaPart &sdta)
{
    // "LIST"
    if (out.writeRawData(sdta._LIST, 4) != 4)
        return out;

    // Size of the section "pdta"
    out << sdta._sdtaSize;

    // "sdta"
    if (out.writeRawData(sdta._sdta, 4) != 4)
        return out;

    // "smpl" with its size
    if (out.writeRawData("smpl", 4) != 4)
        return out;
    out << sdta._smplSize;

    // 16-bit part
    quint32 sampleLength;
    qint16 * data16;
    quint8 * data24;
    quint64 position = sdta._position + 5 * 4;
    foreach (Sound * sound, sdta._sounds)
    {
        if (sound->isRom())
            continue;

        // Raw data is preferred if available (compressed sf3 data)
        char * rawData = nullptr;
        quint32 rawDataLength = 0;
        if (sdta._isSf3 && sound->isVorbis())
            sound->getRawData(rawData, rawDataLength);
        if (rawDataLength > 0)
        {
            if (out.writeRawData(rawData, rawDataLength) != (int)rawDataLength)
                return out;
            sound->setFilePosition(position, sound->getFilePosition24());
            position += rawDataLength;

            // Possible padding
            if (rawDataLength % 4 != 0)
            {
                int padNumber = 4 - (rawDataLength % 4);
                for (int i = 0; i < padNumber; i++)
                    out.writeRawData("\0", 1);
                position += padNumber;
            }
        }
        else
        {
            sound->getData(sampleLength, data16, data24, false, false);
            sampleLength *= sizeof(qint16);
            if (out.writeRawData((char*)data16, sampleLength) != (int)sampleLength)
                return out;
            sound->setFilePosition(position, sound->getFilePosition24());

            // Extra 46 values
            for (int i = 0; i < 46; i++)
                out.writeRawData("\0\0", 2);

            position += sampleLength + 46 * 2;
        }
    }

    // Possible extra 8-bit part
    if (sdta._sample24bits && !sdta._isSf3)
    {
        // "sm24" with its size
        if (out.writeRawData("sm24", 4) != 4)
            return out;
        out << sdta._sm24Size;

        position += 2 * 4;
        foreach (Sound * sound, sdta._sounds)
        {
            if (sound->isRom())
                continue;

            sound->getData(sampleLength, data16, data24, false, false);

            // No extra 8 bits if the sample comes from a 16-bit soundfont: they are 0
            QByteArray emptyData24;
            if (data24 == nullptr)
                emptyData24.fill('\0', sampleLength);
            const char * extraData = data24 == nullptr ? emptyData24.constData() : (char*)data24;
            if (out.writeRawData(extraData, sampleLength) != (int)sampleLength)
                return out;
            sound->setFilePosition(sound->getFilePosition16(), position);

            // Extra 46 values
            for (int i = 0; i < 46; i++)
                out.writeRawData("\0", 1);

            position += sampleLength + 46;
        }

        // Possible ending 0 (for an even number of bytes)
        if (position % 2)
            out.writeRawData("\0", 1);
    }

    sdta._isValid = true;
    return out;
}

bool Sf2SdtaPart::compressSample(Sound* sound, double quality)
{
    // 16-bit data
    quint32 sampleLength;
    qint16* data16;
    quint8* data24;
    sound->getData(sampleLength, data16, data24, false, false);

    QByteArray compressedData = SampleUtils::compressSample(data16, sampleLength, sound->getUInt32(champ_dwSampleRate), quality);
    if (compressedData.isEmpty())
        return false;

    sound->setRawData(compressedData.data(), compressedData.size(), -1);
    return true;
}
