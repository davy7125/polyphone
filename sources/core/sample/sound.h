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

#ifndef SOUND_H
#define SOUND_H

#include "basetypes.h"
#include "infosound.h"

class QFile;
class QWidget;
class SampleReader;

class Sound
{
public:
    Sound();
    ~Sound();

    // Get information about the sample loaded
    QString getError() { return _error; }
    QString getFileName() { return _fileName; }
    void getData(quint32 &sampleLength, qint16* &data16, quint8* &data24, bool forceReload, bool getCopy);
    QVector<float> getDataFloat(bool forceReload);
    float getPeak(); // Largest absolute value of the data once multiplied by the scale, 1 being the full scale
    float getScale(); // Factor of the data, more than 1 if the original data of an SFe file goes beyond the full scale
    QByteArray getDataHash(); // Hash of the raw data if unchanged (no decompression), otherwise of the data (empty if no data)
    quint32 getUInt32(AttributeType champ); // For everything but the pitch correction
    qint32 getInt32(AttributeType champ); // For the pitch correction

    // Set data
    void set(AttributeType champ, AttributeValue value);
    bool setFileName(QString qStr, bool tryFindRootKey = true);
    void setDataFloat(QVector<float> data);
    void loadSample(bool forceReload = false);
    void copyDataFrom(Sound * sourceSound);

    // Raw data management: data as they are in the file (compressed data of an sf3 file, container of an SFe file)
    bool isRawDataUnchanged();
    void getRawData(char *& rawData, quint32 &rawDataLength); // Nothing if the data have been changed
    QByteArray readRawData(); // Same, without keeping them in memory if they are not already there
    void setRawData(const char *rawData, quint32 rawDataLength, qint64 containerLength); // See getContainerLength
    bool isVorbis() { return isRawDataUnchanged() && (_info.container.type == Sf2Reader::CONTAINER_NONE ||
                                                      (_info.container.type == Sf2Reader::CONTAINER_VORBIS && _info.container.isPlayable())); }

    // Sample in the ROM of a sound card (sf2): no data, thus silent, until other data are set
    void setRom(quint32 start, quint32 length);
    bool isRom() { return _info.isRom && _data16 == nullptr && !_info.rawDataAvailable; }

    // Sample of an SFe file: its original data is a container, kept as raw data until other data are set
    void setContainer(const Sf2Reader::ContainerInfo &container, quint32 size, bool isRateMissing);
    const Sf2Reader::ContainerInfo &getContainer() { return _info.container; }
    bool isInContainer() { return _info.container.type != Sf2Reader::CONTAINER_NONE && isRawDataUnchanged(); }
    bool isSilent()
    {
        return _info.isRateMissing || (_info.container.type != Sf2Reader::CONTAINER_NONE && !_info.container.isPlayable() &&
                                       (_data16 == nullptr || isRawDataUnchanged()));
    }
    bool isRateMissing() { return _info.isRateMissing; }

    // Resolution to keep in an SFe file, where each sample has its own: 16 or 24 bits. The one of an audio file is not in champ_bpsFile,
    // the resolution being the same for all the samples of an sf2 file.
    quint16 getResolution();
    quint32 getContainerSize() { return _info.dwContainerSize; }

    // Length of the sample written in the file with its container (unchanged raw data), -1 if it is not in a container
    qint64 getContainerLength() { return isInContainer() ? static_cast<qint64>(_info.dwContainerLength) : -1; }

    // Keep the audio only, from -1 to 1, if the raw data is not in Ogg Vorbis (sample copied in an sf2 or sf3 soundfont). Silence if the
    // container cannot be read.
    void removeContainer();

    // The current data has been written in a container of an SFe file, which is the file of the sample from now on
    void setStored(const Sf2Reader::ContainerInfo &container, quint64 position, quint32 size, quint32 length);

    // Position of the data in the file: 16 bits or compressed data, and the 8 least significant bits of 24-bit data
    quint64 getFilePosition16() { return _info.qwStart; }
    quint64 getFilePosition24() { return _info.qwStart2; }
    void setFilePosition(quint64 position16, quint64 position24) { _info.qwStart = position16; _info.qwStart2 = position24; }
    quint32 getRomStart() { return _info.dwRomStart; }
    quint32 getRomLength() { return _info.dwRomLength; }

private:
    QString _fileName;
    QString _error;
    InfoSound _info;
    qint16* _data16;
    quint8* _data24;
    char* _rawData;
    quint32 _rawDataLength;
    bool _isStored; // The data in memory is the one of the file, even if it has been changed since the opening
    SampleReader* _reader;
    float _scale;
    float _peak; // Negative if not computed for the current data
    QByteArray _dataHash; // Empty if not computed for the current data

    void setData(qint16* data16, quint8* data24, quint32 length);
    void determineRootKey();
    void decompressData();
};

#endif // SOUND_H
