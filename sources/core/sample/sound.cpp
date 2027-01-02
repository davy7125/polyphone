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

#include "sound.h"
#include <QFileInfo>
#include <QCryptographicHash>
#include "samplereader.h"
#include "samplereaderfactory.h"
#include "sampleutils.h"
#include "samplecontainer.h"

Sound::Sound() :
    _fileName(""),
    _data16(nullptr),
    _data24(nullptr),
    _rawData(nullptr),
    _rawDataLength(0),
    _isStored(false),
    _reader(nullptr),
    _scale(1.0f),
    _peak(-1.0f)
{}

Sound::~Sound()
{
    delete _reader;

    delete [] _data16;
    _data16 = nullptr;

    delete [] _data24;
    _data24 = nullptr;

    delete [] _rawData;
    _rawData = nullptr;
}

bool Sound::setFileName(QString qStr, bool tryFindRootKey)
{
    _fileName = qStr;
    bool isOk = false;

    // Initialize the reader
    if (_reader != nullptr)
        delete _reader;
    _reader = SampleReaderFactory::getSampleReader(_fileName);

    // Get information about the sample
    if (_reader != nullptr)
    {
        SampleReader::SampleReaderResult result = _reader->getInfo(&_info);
        switch (result)
        {
        case SampleReader::FILE_CORRUPT:
            _error = QObject::tr("Corrupted file: \"%1\"").arg(_fileName);
            break;
        case SampleReader::FILE_NOT_FOUND:
            _error = QObject::tr("Cannot find file \"%1\"").arg(_fileName);
            break;
        case SampleReader::FILE_NOT_READABLE:
            _error = QObject::tr("Cannot open file \"%1\"").arg(_fileName);
            break;
        case SampleReader::FILE_NOT_SUPPORTED:
            _error = QObject::tr("File not supported: \"%1\"").arg(_fileName);
            break;
        case SampleReader::FILE_OK:
            isOk = true;
            break;
        }
    }
    else
        _info.reset();

    if (!_info.pitchDefined && tryFindRootKey)
        determineRootKey();

    return isOk;
}

void Sound::getData(quint32 &sampleLength, qint16* &data16, quint8* &data24, bool forceReload, bool getCopy)
{
    loadSample(forceReload);
    sampleLength = (_data16 == nullptr) ? 0 : _info.dwLength;

    if (getCopy && _data16 != nullptr)
    {
        qint16* copy16 = new qint16[_info.dwLength];
        memcpy(copy16, _data16, _info.dwLength * sizeof(qint16));
        data16 = copy16;
    }
    else
        data16 = _data16;

    if (getCopy && _data24 != nullptr)
    {
        quint8* copy24 = new quint8[_info.dwLength];
        memcpy(copy24, _data24, _info.dwLength * sizeof(quint8));
        data24 = copy24;
    }
    else
        data24 = _data24;
}

float Sound::getPeak()
{
    // Computed once for the current data
    if (_peak < 0.0f)
    {
        loadSample();
        qint32 max = 0;
        if (_data16 != nullptr)
        {
            for (quint32 i = 0; i < _info.dwLength; i++)
            {
                qint32 value = static_cast<qint32>(_data16[i]) * 256 + (_data24 == nullptr ? 0 : _data24[i]);
                if (value < 0)
                    value = -value;
                if (value > max)
                    max = value;
            }
        }
        _peak = static_cast<float>(max) / 8388608.0f * _scale;
    }
    return _peak;
}

float Sound::getScale()
{
    loadSample();
    return _scale;
}

QByteArray Sound::getDataHash()
{
    // Computed once for the current data
    if (_dataHash.isEmpty())
    {
        QCryptographicHash hash(QCryptographicHash::Sha1);
        if (this->isRawDataUnchanged())
        {
            // Compressed data are not decompressed
            char * rawData;
            quint32 rawDataLength;
            this->getRawData(rawData, rawDataLength);
            if (rawDataLength == 0)
                return _dataHash;
            hash.addData(QByteArray::fromRawData(rawData, rawDataLength));
        }
        else
        {
            loadSample();
            if (_data16 == nullptr || _info.dwLength == 0)
                return _dataHash;
            hash.addData(QByteArray::fromRawData(reinterpret_cast<const char *>(_data16), _info.dwLength * sizeof(qint16)));

            // Extra 8 bits, ignored if they are all 0 (same as no extra bits)
            if (_data24 != nullptr)
            {
                for (quint32 i = 0; i < _info.dwLength; i++)
                {
                    if (_data24[i] != 0)
                    {
                        hash.addData(QByteArray::fromRawData(reinterpret_cast<const char *>(_data24), _info.dwLength));
                        break;
                    }
                }
            }
        }
        _dataHash = hash.result();
    }
    return _dataHash;
}

QVector<float> Sound::getDataFloat(bool forceReload)
{
    quint32 sampleLength;
    qint16* data16;
    quint8* data24;
    this->getData(sampleLength, data16, data24, forceReload, false);
    QVector<float> data = SampleUtils::int24ToFloat(data16, data24, sampleLength);
    if (_scale != 1.0f)
        for (float &value : data)
            value *= _scale;
    return data;
}

quint32 Sound::getUInt32(AttributeType champ)
{
    quint32 result = 0;
    switch (champ)
    {
    case champ_dwLength:
        // Possibly decompress data first for knowing the final size (already known for a container)
        if (_info.rawDataAvailable && _data16 == nullptr && _info.container.type == Sf2Reader::CONTAINER_NONE)
            loadSample();
        result = _info.dwLength;
        break;
    case champ_dwStartLoop:
        result = _info.loops.empty() ? 0 : _info.loops[0].first;
        break;
    case champ_dwEndLoop:
        result = _info.loops.empty() ? 0 : _info.loops[0].second;
        break;
    case champ_dwSampleRate:
        result = _info.dwSampleRate;
        break;
    case champ_bpsFile:
        result = _info.wBpsFile;
        break;
    case champ_wChannel:
        result = _info.wChannel;
        break;
    case champ_wChannels:
        result = _info.wChannels;
        break;
    case champ_byOriginalPitch:
        result = _info.dwRootKey;
        break;
    case champ_pitchDefined:
        result = (_info.pitchDefined ? 1 : 0);
        break;
    case champ_rawDataAvailable:
        result = (_info.rawDataAvailable ? 1 : 0);
        break;
    default:
        break;
    }
    return result;
}

qint32 Sound::getInt32(AttributeType champ)
{
    qint32 result = 0;
    switch (champ)
    {
    case champ_chPitchCorrection:
        result = -_info.iFineTune; // The correction is the opposite value
        break;
    default:
        break;
    }
    return result;
}

void Sound::setData(qint16* data16, quint8* data24, quint32 length)
{
    // Delete possible existing raw data since there are now obsolete
    delete [] _rawData;
    _rawData = nullptr;
    _isStored = false;
    _scale = 1.0f;
    _peak = -1.0f;
    _dataHash.clear();

    if (_info.isRom && length == 0)
    {
        // No data for a sample in a ROM (tool applied on it, or data removed by an undo): the original sample is back
        delete [] data16;
        delete [] data24;
        delete [] _data16;
        _data16 = nullptr;
        delete [] _data24;
        _data24 = nullptr;
        _info.rawDataAvailable = false;
        _info.dwLength = _info.dwRomLength;
        return;
    }

    if (_data16 != nullptr && length == _info.dwLength)
    {
        if (data16 == nullptr)
            _data16 = nullptr;
        else
        {
            // Copy data into the existing array (as a precaution if _data16 is being read by a voice in the synth)
            memcpy(_data16, data16, length * sizeof(qint16));
            delete [] data16;
        }
    }
    else
    {
        if (_data16 != nullptr)
            delete [] _data16;
        _data16 = data16;
    }

    if (_data24 != nullptr && length == _info.dwLength)
    {
        if (data24 == nullptr)
            _data24 = nullptr;
        else
        {
            // Copy data into the existing array (as a precaution if _data16 is being read by a voice in the synth)
            memcpy(_data24, data24, length * sizeof(quint8));
            delete [] data24;
        }
    }
    else
    {
        if (_data24 != nullptr)
            delete [] _data24;
        _data24 = data24;
    }

    _info.dwLength = length;
}

void Sound::setDataFloat(QVector<float> data)
{
    qint16 * data16;
    quint8 * data24;
    SampleUtils::floatToInt24(data, data16, data24);
    setData(data16, data24, data.length());
}

void Sound::set(AttributeType champ, AttributeValue value)
{
    switch (champ)
    {
    case champ_dwStart16:
        // Sample start (16 bits), in a file whose positions have 32 bits (see setFilePosition)
        _info.qwStart = value.dwValue;
        break;
    case champ_dwStart24:
        // Sample start (extra 8 bits)
        _info.qwStart2 = value.dwValue;
        break;
    case champ_dwLength:
        // Sample length (complete length is sample length * bytes per sample)
        _info.dwLength = value.dwValue;
        break;
    case champ_dwStartLoop:
        // Loop start
        if (_info.loops.empty())
            _info.loops << QPair<quint32, quint32>(value.dwValue, value.dwValue);
        else
            _info.loops[0].first = value.dwValue;
        break;
    case champ_dwEndLoop:
        // Loop end
        if (_info.loops.empty())
            _info.loops << QPair<quint32, quint32>(value.dwValue, value.dwValue);
        else
            _info.loops[0].second = value.dwValue;
        break;
    case champ_dwSampleRate:
        // Sample rate
        _info.dwSampleRate = value.dwValue;
        _info.isRateMissing = false;
        break;
    case champ_wChannel:
        // Channel used (left / right)
        _info.wChannel = value.wValue;
        break;
    case champ_wChannels:
        // Number of channels
        _info.wChannels = value.wValue;
        break;
    case champ_bpsFile:
        // Resolution (16 / 24)
        _info.wBpsFile = value.wValue;
        break;
    case champ_byOriginalPitch:
        // Root key in semitones
        _info.dwRootKey = value.bValue;
        break;
    case champ_chPitchCorrection:
        // Root key correction in cents
        _info.iFineTune = -value.cValue; // Fine tune is the opposite of correction
        break;
    case champ_rawDataAvailable:
        _info.rawDataAvailable = value.cValue ? true : false;
        break;
    default:
        break;
    }
}

void Sound::determineRootKey()
{
    // Try to find the root key with the help of the file name
    QFileInfo fileInfo(_fileName);
    QString nameNoExtension = fileInfo.completeBaseName().toLower();

    // First attempt: find a note name (standard taken being C4 = 60)
    static QRegularExpression keyNameRegex("([a-g])([#b]?)(-?[0-9]+)");
    bool keyFound = false;
    unsigned int key = 0;
    QRegularExpressionMatch match = keyNameRegex.match(nameNoExtension);
    if (match.hasMatch())
    {
        QString captured = match.captured(1);
        switch (captured[0].toLatin1())
        {
        case 'c':
            key = 0;
            break;
        case 'd':
            key = 2;
            break;
        case 'e':
            key = 4;
            break;
        case 'f':
            key = 5;
            break;
        case 'g':
            key = 7;
            break;
        case 'a':
            key = 9;
            break;
        case 'b':
            key = 11;
            break;
        default:
            break;
        }
        if (match.captured(2) == "b")
            key--;
        else if (match.captured(2) == "#")
            key++;
        key += 12 * (1 + match.captured(3).toInt());

        if (key > 0 && key < 128)
            keyFound = true;
    }

    // Second attempt: search the numeric name of the key
    if (!keyFound)
    {
        static QRegularExpression reg = QRegularExpression("[^0-9]");
        QStringList listeNum = nameNoExtension.replace(reg, "-").split("-", Qt::SkipEmptyParts);
        if (!listeNum.isEmpty())
        {
            // We study the last part
            key = listeNum.last().toUInt();
            if (key < 128)
                keyFound = true;
        }
    }

    if (keyFound)
    {
        _info.dwRootKey = key;
        _info.pitchDefined = true;
    }
}

void Sound::loadSample(bool forceReload)
{
    // The sample is maybe already loaded
    if ((_data16 != nullptr && !forceReload) || _reader == nullptr)
        return;

    // Nothing to read in the file if the sample is in a ROM
    if (this->isRom())
        return;

    if (forceReload)
    {
        delete [] _rawData;
        _rawData = nullptr;
        _rawDataLength = 0;

        // Current length / channel
        quint32 oldLength = _info.dwLength;
        quint16 channel = _info.wChannel;

        // Update the details and keep the channel number
        _reader->getInfo(&_info);
        _info.wChannel = channel;

        if (_info.rawDataAvailable)
        {
            // Update the raw data
            _reader->getRawData(_rawData, _rawDataLength);
        }

        // Write over the current data or replace the pointer
        qint16* newData16;
        quint8* newData24;
        float scale = 1.0f;
        _reader->getData(newData16, newData24, _rawData, _rawDataLength, scale);

        quint32 newLength = _info.dwLength;
        _info.dwLength = oldLength;
        this->setData(newData16, newData24, newLength);
        _scale = scale;
    }
    else if (_data16 == nullptr)
    {
        if (_info.rawDataAvailable && _rawData == nullptr)
            _reader->getRawData(_rawData, _rawDataLength);
        _reader->getData(_data16, _data24, _rawData, _rawDataLength, _scale);
        _peak = -1.0f;
    }
}

void Sound::setRom(quint32 start, quint32 length)
{
    _info.isRom = true;
    _info.dwRomStart = start;
    _info.dwRomLength = length;
    _info.dwLength = length;
}

void Sound::setContainer(const Sf2Reader::ContainerInfo &container, quint32 size, bool isRateMissing)
{
    _info.container = container;
    _info.dwContainerSize = size;
    _info.dwContainerLength = _info.dwLength;
    _info.isRateMissing = isRateMissing;
    _info.rawDataAvailable = (size > 0);
    _info.wBpsFile = container.isPlayable() && container.bits > 16 ? 24 : 16;
}

void Sound::setStored(const Sf2Reader::ContainerInfo &container, quint64 position, quint32 size, quint32 length)
{
    if (!this->isRawDataUnchanged())
    {
        delete [] _rawData;
        _rawData = nullptr;
        _dataHash.clear();
    }
    _info.isRom = false;
    _info.dwLength = length;
    this->setContainer(container, size, _info.isRateMissing);
    this->setFilePosition(position, 0);
    _isStored = true;
}

quint16 Sound::getResolution()
{
    const quint16 bits = _info.wBpsFile > 0 ? _info.wBpsFile : _info.wBpsSource;
    if (bits > 0)
        return bits > 16 ? 24 : 16;

    // Computed data: 24 bits if they are used
    loadSample();
    if (_data16 != nullptr && _data24 != nullptr)
        for (quint32 i = 0; i < _info.dwLength; i++)
            if (_data24[i] != 0)
                return 24;
    return 16;
}

void Sound::removeContainer()
{
    if (_info.container.type == Sf2Reader::CONTAINER_NONE)
        return;
    const bool isSilent = this->isSilent();
    if (isSilent)
        this->setDataFloat(QVector<float>(qMin(_info.dwLength, 28800000u), 0.0f));
    else if (this->getScale() > 1.0f)
        this->setDataFloat(this->getDataFloat(false));
    else if (this->isVorbis())
        return;
    delete [] _rawData;
    _rawData = nullptr;
    _info.rawDataAvailable = false;
    _info.container = Sf2Reader::ContainerInfo();
    _info.isRateMissing = false;
    _isStored = false;
    _dataHash.clear();
}

bool Sound::isRawDataUnchanged()
{
    return _info.rawDataAvailable && (_data16 == nullptr || _rawData != nullptr || _isStored);
}

void Sound::getRawData(char* &rawData, quint32 &rawDataLength)
{
    // The compressed data of the file are obsolete if the sample has been changed
    if (this->isRawDataUnchanged() && _rawData == nullptr && _reader != nullptr)
        _reader->getRawData(_rawData, _rawDataLength);

    rawData = _rawData;
    rawDataLength = (rawData == nullptr) ? 0 : _rawDataLength;
}

QByteArray Sound::readRawData()
{
    if (!this->isRawDataUnchanged())
        return QByteArray();
    if (_rawData != nullptr)
        return QByteArray(_rawData, _rawDataLength);

    QByteArray result;
    char * rawData = nullptr;
    quint32 rawDataLength = 0;
    if (_reader != nullptr && _reader->getRawData(rawData, rawDataLength) == SampleReader::FILE_OK && rawData != nullptr)
        result = QByteArray(rawData, rawDataLength);
    delete [] rawData;
    return result;
}

void Sound::setRawData(const char * rawData, quint32 rawDataLength, qint64 containerLength)
{
    delete [] _data16;
    _data16 = nullptr;
    delete [] _data24;
    _data24 = nullptr;
    delete [] _rawData;
    _rawData = new char[rawDataLength];
    memcpy(_rawData, rawData, rawDataLength);
    _rawDataLength = rawDataLength;
    _info.rawDataAvailable = true;
    _scale = 1.0f;
    _peak = -1.0f;
    _dataHash.clear();
    _isStored = false;

    // Data of an sf3 file, or container: the file may have been saved since with another one (undo)
    _info.container = Sf2Reader::ContainerInfo();
    if (containerLength >= 0)
    {
        Sf2Reader::MemorySource source(rawData, rawDataLength);
        _info.dwLength = static_cast<quint32>(containerLength);
        this->setContainer(SampleContainer::readInfo(source, 0, rawDataLength), rawDataLength, _info.isRateMissing);
    }
}

void Sound::copyDataFrom(Sound * sourceSound)
{
    // Copying raw data if possible
    _info.rawDataAvailable = false;
    _isStored = false;
    _info.container = Sf2Reader::ContainerInfo();
    _info.isRateMissing = sourceSound->_info.isRateMissing;
    _info.wBpsSource = sourceSound->_info.wBpsSource;
    if (sourceSound->isRawDataUnchanged())
    {
        // Raw data from source
        char * rawData;
        quint32 rawDataLength;
        sourceSound->getRawData(rawData, rawDataLength);

        if (rawData != nullptr && rawDataLength > 0)
        {
            // Copy
            _rawData = new char[rawDataLength];
            memcpy(this->_rawData, rawData, rawDataLength);
            _rawDataLength = rawDataLength;
            _info.rawDataAvailable = true;
            _info.container = sourceSound->_info.container;
            _info.dwContainerSize = sourceSound->_info.dwContainerSize;
            _info.dwContainerLength = sourceSound->_info.dwContainerLength;
        }
    }

    // Load data16 + data24
    quint32 sampleLength;
    sourceSound->getData(sampleLength, _data16, _data24, false, true);
    _info.dwLength = sampleLength;
    if (_info.container.type != Sf2Reader::CONTAINER_NONE)
        _info.dwLength = _info.dwContainerLength; // Also if it cannot be decoded
    _scale = sourceSound->_scale;
    _peak = -1.0f;
    _dataHash.clear();

    // No data but an address if the source is in a ROM
    _info.isRom = false;
    if (sourceSound->isRom())
        this->setRom(sourceSound->getRomStart(), sourceSound->getRomLength());
}
