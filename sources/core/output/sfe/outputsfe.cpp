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
#include "outputsfe.h"
#include <QCryptographicHash>
#include <QDate>
#include <QSaveFile>
#include "samplecontainer.h"
#include "samplewriterflac.h"
#include "sfeconversion.h"
#include "sferules.h"
#include "soundfontmanager.h"
#include "soundfont.h"
#include "soundfonts.h"

const QString OutputSfe::SOFTWARE = "Polyphone 3.0";

/// Binary data

static void add16(QByteArray &data, quint32 value)
{
    data.append(static_cast<char>(value & 0xFF));
    data.append(static_cast<char>((value >> 8) & 0xFF));
}

static void add32(QByteArray &data, quint32 value)
{
    add16(data, value & 0xFFFF);
    add16(data, value >> 16);
}

static void add64(QByteArray &data, quint64 value)
{
    add32(data, static_cast<quint32>(value & 0xFFFFFFFF));
    add32(data, static_cast<quint32>(value >> 32));
}

// Name of 40 bytes: the first 20 ones in pdta and the last ones in xdta, a character being possibly cut between them
static void addName(QByteArray &pdta, QByteArray &xdta, QString name)
{
    while (name.toUtf8().size() > 40)
        name.chop(1); // Possibly half a character, then replaced: removed by the next step
    if (!name.isEmpty() && name.at(name.size() - 1).isHighSurrogate())
        name.chop(1);
    QByteArray bytes = name.toUtf8();
    bytes.append(QByteArray(40 - bytes.size(), '\0'));
    pdta.append(bytes.constData(), 20);
    xdta.append(bytes.constData() + 20, 20);
}

void OutputSfe::addChunk(QByteArray &data, const char * name, const QByteArray &content, const char * listType) const
{
    // The size does not include the pad byte following an odd number of bytes
    const quint64 size = static_cast<quint64>(content.size()) + (listType == nullptr ? 0 : 4);
    data.append(name, 4);
    if (_is64Bits)
        add64(data, size);
    else
        add32(data, static_cast<quint32>(size));
    if (listType != nullptr)
        data.append(listType, 4);
    data.append(content);
    if (size % 2 == 1)
        data.append('\0');
}

/// File

OutputSfe::OutputSfe() : AbstractOutput(),
    _sm(nullptr),
    _sf2Index(-1),
    _is64Bits(false)
{}

void OutputSfe::processInternal(QString fileName, SoundfontManager * sm, bool &success, QString &error, int sf2Index, QMap<QString, QVariant> & options)
{
    Q_UNUSED(options)
    _sm = sm;
    _sf2Index = sf2Index;

    // Check that we don't save over another soundfont already open
    EltID id(elementSf2, sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        if (i != sf2Index && QString::compare(_sm->getQstr(EltID(elementSf2, i), champ_filenameInitial), fileName, Qt::CaseSensitive) == 0)
        {
            success = false;
            error = QCoreApplication::translate("OutputSf", "please close the file before overriding it");
            return;
        }
    }

    // Normally already done by the caller, which tells what has been lost
    if (_sm->getFormat(sf2Index) != FORMAT_SFE)
    {
        SfeConversion conversion(_sm);
        conversion.convertToSfe(sf2Index, false);
        setWarning(conversion.getLosses().join("; "));
    }

    // The sizes have 64 bits only if they are necessary, which is not always known before writing the samples
    _is64Bits = this->getMaxSampleSize() > 0xF0000000;
    error = this->write(fileName);
    success = error.isEmpty();
    if (success)
    {
        _sm->clearNewEditing();
        _sm->markAsSaved(sf2Index);
    }
}

QString OutputSfe::write(QString fileName)
{
    // Everything is written in a temporary file, which replaces the destination only if it is complete: the samples may be read
    // in the file replaced, and it must not be lost if the writing fails
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
        return QCoreApplication::translate("OutputSf", "cannot create file \"%1\"").arg(fileName);

    // Indexes in the file
    _samples.clear();
    _sampleIndexes.clear();
    _instrumentIndexes.clear();
    EltID id(elementInst, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
        _instrumentIndexes.insert(i, _instrumentIndexes.count());
    id.typeElement = elementSmpl;
    foreach (int i, _sm->getSiblings(id))
    {
        _sampleIndexes.insert(i, _samples.count());
        _samples << StoredSample{ i, Sf2Reader::ContainerInfo(), 0, 0, 0 };
    }

    // "RIFF" (or "RIFS"), size, "SFe4", then the INFO list: both are written again once the samples are known, with the same size
    const int headerSize = _is64Bits ? 12 : 8;
    QByteArray header(_is64Bits ? "RIFS" : "RIFF");
    header.append(QByteArray(headerSize - 4, '\0')).append("SFe4");
    header.append(this->getInfo());
    const quint64 listPosition = static_cast<quint64>(header.size());
    header.append("LIST").append(QByteArray(headerSize - 4, '\0')).append("sdta");
    header.append("smpl").append(QByteArray(headerSize - 4, '\0'));
    const quint64 smplPosition = static_cast<quint64>(header.size());
    bool isValid = file.write(header) == header.size();

    // Samples
    if (isValid)
    {
        QString error = this->writeSamples(file);
        if (!error.isEmpty())
            return error;
    }
    const quint64 smplSize = static_cast<quint64>(file.pos()) - smplPosition; // Always even

    // Presets, instruments and headers of the samples
    QByteArray pdta;
    addChunk(pdta, "LIST", this->getPdta(), "pdta");
    isValid = isValid && file.write(pdta) == pdta.size();
    const quint64 size = static_cast<quint64>(file.pos());
    if (!_is64Bits && size > 0xFFFFFFFF)
        return QCoreApplication::translate("OutputSf", "cannot write file \"%1\"").arg(fileName); // Not possible: see getMaxSampleSize
    if (_is64Bits && size <= 0xFFFFFFFF && isValid)
    {
        // Smaller than expected
        file.cancelWriting();
        file.commit();
        _is64Bits = false;
        return this->write(fileName);
    }

    // Everything that was not known
    auto addSize = [this](QByteArray &data, quint64 value) {
        if (_is64Bits)
            add64(data, value);
        else
            add32(data, static_cast<quint32>(value));
    };
    header = _is64Bits ? "RIFS" : "RIFF";
    addSize(header, size - static_cast<quint64>(headerSize));
    header.append("SFe4").append(this->getInfo());
    isValid = isValid && static_cast<quint64>(header.size()) == listPosition;
    header.append("LIST");
    addSize(header, smplSize + static_cast<quint64>(headerSize) + 4);
    header.append("sdta").append("smpl");
    addSize(header, smplSize);
    isValid = isValid && file.seek(0) && file.write(header) == header.size();

    // The last data may still be in the buffer: they are part of the check
    if (!isValid || !file.flush())
        return QCoreApplication::translate("OutputSf", "cannot write file \"%1\": the disk may be full").arg(fileName);
    if (!file.commit())
    {
        QString error = QCoreApplication::translate("OutputSf", "cannot write file \"%1\"").arg(fileName);
        if (file.error() != QFileDevice::NoError)
            error += " (" + file.errorString() + ")";
        return error;
    }

    this->updateSoundfont(fileName, smplPosition);
    return "";
}

void OutputSfe::updateSoundfont(QString fileName, quint64 smplPosition)
{
    EltID id(elementSf2, _sf2Index);
    _sm->set(id, champ_ISFT, SOFTWARE);
    SfVersionTag version;
    version.wMajor = 4;
    version.wMinor = 0;
    AttributeValue value;
    value.sfVerValue = version;
    _sm->set(id, champ_IFIL, value);
    _sm->set(id, champ_filenameInitial, fileName);
    _sm->set(id, champ_filenameForData, fileName);

    // The data of the samples is now in the new file
    value.wValue = 16;
    for (const StoredSample &sample : _samples)
    {
        EltID idSmpl(elementSmpl, _sf2Index, sample.index);
        _sm->set(idSmpl, champ_filenameForData, fileName);
        _sm->getSound(idSmpl)->setStored(sample.container, smplPosition + sample.position, sample.size, sample.length);
        if (sample.container.isPlayable() && sample.container.bits > 16)
            value.wValue = 24;
    }
    _sm->set(id, champ_wBpsInit, value);
    _sm->set(id, champ_wBpsSave, value);
}

/// Samples

quint64 OutputSfe::getMaxSampleSize()
{
    quint64 size = 0;
    EltID id(elementSmpl, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt = i;
        Sound * sound = _sm->getSound(id);
        if (sound->isInContainer())
            size += sound->getContainerSize() + 1;
        else // In the worst case, FLAC adds a little to the size of the values (ROM and sf3 samples included)
            size += static_cast<quint64>(sound->getUInt32(champ_dwLength)) * 3 * 17 / 16 + 1024;
    }
    return size;
}

QString OutputSfe::writeSamples(QIODevice &file)
{
    // Silence written instead of a container that is not in the file, at most (10 minutes at 48 kHz)
    const quint32 MAX_SILENCE = 28800000;

    // Identical containers are written once
    QHash<QByteArray, int> storedSamples;

    quint64 position = 0;
    for (int i = 0; i < _samples.count(); i++)
    {
        StoredSample &sample = _samples[i];
        EltID id(elementSmpl, _sf2Index, sample.index);
        Sound * sound = _sm->getSound(id);
        const quint32 sampleRate = sound->isRateMissing() ? 0 : sound->getUInt32(champ_dwSampleRate);

        QByteArray data;
        sample.length = sound->getUInt32(champ_dwLength);
        if (sound->isInContainer() || sound->isVorbis())
        {
            // Audio not changed: same container. The data of an sf3 file is one too.
            data = sound->readRawData();
            if (data.isEmpty())
                return QCoreApplication::translate("OutputSf", "cannot read the data of the sample \"%1\"").arg(_sm->getQstr(id, champ_name));
        }
        else if (sound->isRom() || sound->isSilent())
        {
            sample.length = qMin(sample.length, MAX_SILENCE);
            data = SampleWriterFlac::encode(nullptr, nullptr, sample.length, sampleRate, false);
        }
        else
        {
            quint32 length;
            qint16 * data16;
            quint8 * data24;
            sound->getData(length, data16, data24, false, false);
            if (length != sample.length || (length > 0 && data16 == nullptr))
                return QCoreApplication::translate("OutputSf", "cannot read the data of the sample \"%1\"").arg(_sm->getQstr(id, champ_name));
            data = SampleWriterFlac::encode(data16, data24, length, sampleRate, sound->getUInt32(champ_bpsFile) > 16);
        }
        if (data.isEmpty())
            return QCoreApplication::translate("OutputSf", "cannot compress the sample \"%1\"").arg(_sm->getQstr(id, champ_name));

        // Containers at an even position
        Sf2Reader::MemorySource source(data.constData(), static_cast<size_t>(data.size()));
        sample.container = SampleContainer::readInfo(source, 0, static_cast<quint32>(data.size()));
        sample.size = static_cast<quint32>(data.size());
        const QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256);
        if (storedSamples.contains(hash))
        {
            sample.position = _samples[storedSamples[hash]].position;
            continue;
        }
        storedSamples.insert(hash, i);
        sample.position = position;
        if (data.size() % 2 == 1)
            data.append('\0');
        if (file.write(data) != data.size())
            break; // Detected later
        position += static_cast<quint64>(data.size());
    }
    return "";
}

void OutputSfe::getSampleHeaders(QByteArray &pdta, QByteArray &xdta)
{
    EltID id(elementSmpl, _sf2Index);
    for (const StoredSample &sample : _samples)
    {
        id.indexElt = sample.index;
        addName(pdta, xdta, _sm->getQstr(id, champ_name));
        const quint64 end = sample.position + sample.size;
        add32(pdta, static_cast<quint32>(sample.position & 0xFFFFFFFF));
        add32(pdta, static_cast<quint32>(end & 0xFFFFFFFF));
        add32(pdta, _sm->get(id, champ_dwStartLoop).dwValue);
        add32(pdta, _sm->get(id, champ_dwEndLoop).dwValue);
        add32(pdta, _sm->getSound(id)->isRateMissing() ? 0 : _sm->get(id, champ_dwSampleRate).dwValue);
        pdta.append(static_cast<char>(_sm->get(id, champ_byOriginalPitch).bValue));
        pdta.append(static_cast<char>(_sm->get(id, champ_chPitchCorrection).cValue));
        const quint32 link = static_cast<quint32>(_sampleIndexes.value(static_cast<int>(_sm->get(id, champ_wSampleLink).dwValue), 0));
        add16(pdta, link & 0xFFFF);
        add16(pdta, static_cast<quint32>(_sm->get(id, champ_sfSampleType).sfLinkValue) & 0x7FEF);

        // Upper bits of the positions and of the link, length of the sample instead of its rate
        add32(xdta, static_cast<quint32>(sample.position >> 32));
        add32(xdta, static_cast<quint32>(end >> 32));
        add64(xdta, 0);
        add32(xdta, sample.length);
        add16(xdta, 0);
        add16(xdta, link >> 16);
        add16(xdta, 0);
    }
    addName(pdta, xdta, "EOS");
    pdta.append(QByteArray(26, '\0'));
    xdta.append(QByteArray(26, '\0'));
}

/// General information

// Date of a soundfont, written in any way in the files of the other formats: year, month and day as numbers, or a text in one of the
// languages of Polyphone ("mardi 14 décembre 2021, 14:31:23"). Not valid if it is not understood, or ambiguous ("3/4/2000").
static QDate readDate(QString text)
{
    // Year first
    static const QRegularExpression yearFirstRegex("^([0-9]{4})[^0-9a-zA-Z]{1,3}([0-9]{1,2})[^0-9a-zA-Z]{1,3}([0-9]{1,2})(?![0-9])");
    QRegularExpressionMatch match = yearFirstRegex.match(text);
    if (match.hasMatch())
        return QDate(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());

    // Year at the end: the order of the day and of the month is known if one of them is more than 12
    static const QRegularExpression yearLastRegex("^([0-9]{1,2})[^0-9a-zA-Z]{1,3}([0-9]{1,2})[^0-9a-zA-Z]{1,3}([0-9]{4})(?![0-9])");
    match = yearLastRegex.match(text);
    if (match.hasMatch())
    {
        const int value1 = match.captured(1).toInt(), value2 = match.captured(2).toInt();
        if (value1 <= 12 && value2 <= 12 && value1 != value2)
            return QDate();
        return QDate(match.captured(3).toInt(), value1 > 12 ? value2 : value1, value1 > 12 ? value1 : value2);
    }

    // Name of the month, a day and a year in any order, the time being removed
    static const QRegularExpression timeRegex("[0-9]{1,2}:[0-9]{2}(:[0-9]{2})?");
    static const QRegularExpression separatorRegex("[\\s,./-]+");
    static const QRegularExpression dayRegex("^([0-9]{1,2})(st|nd|rd|th|er)?$");
    static const QRegularExpression yearRegex("^[0-9]{4}$");
    const QStringList words = text.toLower().remove(timeRegex).split(separatorRegex, Qt::SkipEmptyParts);
    int day = 0, month = 0, year = 0;
    for (const QString &word : words)
    {
        if (day == 0 && dayRegex.match(word).hasMatch())
            day = dayRegex.match(word).captured(1).toInt();
        else if (year == 0 && yearRegex.match(word).hasMatch())
            year = word.toInt();
    }
    if (day == 0 || year == 0)
        return QDate();
    QList<QLocale> locales;
    locales << QLocale::c() << QLocale();
    for (const char * language : { "fr", "de", "es", "it", "pt", "nl", "pl", "cs", "ca", "da", "ru", "sr", "sr_Latn" })
        locales << QLocale(language);
    for (const QLocale &locale : locales)
    {
        for (int i = 1; i <= 12 && month == 0; i++)
            for (QString name : { locale.monthName(i, QLocale::LongFormat), locale.monthName(i, QLocale::ShortFormat),
                                  locale.standaloneMonthName(i, QLocale::LongFormat) })
                if (words.contains(name.toLower().remove('.')))
                    month = i;
        if (month != 0)
            break;
    }
    return QDate(year, month, day);
}

QString OutputSfe::toSfeDate(QString date)
{
    date = date.trimmed();
    static const QRegularExpression dateTimeRegex("^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$");
    if (dateTimeRegex.match(date).hasMatch() && QDateTime::fromString(date, Qt::ISODate).isValid())
        return date;
    QDate result = readDate(date);
    return result.isValid() && result.year() >= 1 ? result.toString("yyyy-MM-dd") : "";
}

QByteArray OutputSfe::getInfo()
{
    EltID id(elementSf2, _sf2Index);
    QByteArray info;

    // Version 4.0
    QByteArray content;
    add16(content, 4);
    add16(content, 0);
    addChunk(info, "ifil", content);

    // Texts in UTF-8, ended by one or two zeros so that the size is even
    auto addText = [this, &info](const char * name, QString text) {
        QByteArray data = text.toUtf8();
        data.append(QByteArray(data.size() % 2 == 0 ? 2 : 1, '\0'));
        addChunk(info, name, data);
    };
    QString text = _sm->getQstr(id, champ_ISNG);
    addText("isng", text.isEmpty() ? "SFe 4" : text);
    addText("INAM", _sm->getQstr(id, champ_name));
    const QPair<const char *, QString> texts[] = {
        { "ICRD", toSfeDate(_sm->getQstr(id, champ_ICRD)) }, { "IENG", _sm->getQstr(id, champ_IENG) },
        { "IPRD", _sm->getQstr(id, champ_IPRD) }, { "ICOP", _sm->getQstr(id, champ_ICOP) },
        { "ICMT", _sm->getQstr(id, champ_ICMT) }, { "ISFT", SOFTWARE }
    };
    for (const QPair<const char *, QString> &pair : texts)
        if (!pair.second.isEmpty())
            addText(pair.first, pair.second);

    // Default modulators, always present, and the curves
    QByteArray records, extendedRecords;
    quint32 count = 0;
    addModulators(EltID(elementSf2Mod, _sf2Index), records, extendedRecords, count);
    records.append(QByteArray(10, '\0'));
    addChunk(info, "DMOD", records);
    if (!extendedRecords.isEmpty())
    {
        extendedRecords.append(QByteArray(16, '\0'));
        addChunk(info, "XMOD", extendedRecords);
    }
    const std::vector<SfeCurve> &curves = _sm->getSoundfonts()->getSoundfont(_sf2Index)->getCurves();
    if (!curves.empty())
    {
        content.clear();
        add32(content, static_cast<quint32>(curves.size()));
        for (const SfeCurve &curve : curves)
        {
            QByteArray name1, name2;
            addName(name1, name2, QString::fromStdString(curve.name));
            content.append(name1).append(name2);
            add16(content, static_cast<quint32>(curve.points.size()));
            for (const SfeCurve::Point &point : curve.points)
            {
                add16(content, point.x);
                add16(content, point.y);
            }
        }
        addChunk(info, "CURV", content);
    }

    // Extension of pdta
    QByteArray xdta;
    for (bool isPreset : { true, false })
    {
        Level level = this->getLevel(isPreset);
        addChunk(xdta, isPreset ? "phdr" : "inst", level.extendedHeaders);
        addChunk(xdta, isPreset ? "pbag" : "ibag", level.extendedBags);
        addChunk(xdta, isPreset ? "pmod" : "imod", level.extendedModulators);
        addChunk(xdta, isPreset ? "pgen" : "igen", QByteArray(4, '\0'));
    }
    QByteArray sampleHeaders, extendedSampleHeaders;
    this->getSampleHeaders(sampleHeaders, extendedSampleHeaders);
    addChunk(xdta, "shdr", extendedSampleHeaders);
    addChunk(info, "LIST", xdta, "xdta");

    QByteArray list;
    addChunk(list, "LIST", info, "INFO");
    return list;
}

/// Presets and instruments

QByteArray OutputSfe::getPdta()
{
    QByteArray pdta;
    for (bool isPreset : { true, false })
    {
        Level level = this->getLevel(isPreset);
        addChunk(pdta, isPreset ? "phdr" : "inst", level.headers);
        addChunk(pdta, isPreset ? "pbag" : "ibag", level.bags);
        addChunk(pdta, isPreset ? "pmod" : "imod", level.modulators);
        addChunk(pdta, isPreset ? "pgen" : "igen", level.generators);
    }
    QByteArray sampleHeaders, extendedSampleHeaders;
    this->getSampleHeaders(sampleHeaders, extendedSampleHeaders);
    addChunk(pdta, "shdr", sampleHeaders);
    return pdta;
}

OutputSfe::Level OutputSfe::getLevel(bool isPreset)
{
    Level level;
    auto addHeader = [&level, isPreset](QString name, quint32 preset, quint32 bank, quint32 library, quint32 genre, quint32 morphology) {
        addName(level.headers, level.extendedHeaders, name);
        if (isPreset)
        {
            add16(level.headers, preset);
            add16(level.headers, bank & 0x7FFF);
            add32(level.extendedHeaders, 0);
        }
        add16(level.headers, level.bagCount & 0xFFFF);
        add16(level.extendedHeaders, level.bagCount >> 16);
        if (isPreset)
        {
            add32(level.headers, library);
            add32(level.headers, genre);
            add32(level.headers, morphology);
            level.extendedHeaders.append(QByteArray(12, '\0'));
        }
    };

    EltID id(isPreset ? elementPrst : elementInst, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt = i;
        if (isPreset)
            addHeader(_sm->getQstr(id, champ_name), _sm->get(id, champ_wPreset).wValue, _sm->get(id, champ_wBank).wValue,
                      _sm->get(id, champ_dwLibrary).dwValue, _sm->get(id, champ_dwGenre).dwValue, _sm->get(id, champ_dwMorphology).dwValue);
        else
            addHeader(_sm->getQstr(id, champ_name), 0, 0, 0, 0, 0);

        // Global zone, if it is useful, then the divisions
        EltID idDivision(isPreset ? elementPrstInst : elementInstSmpl, _sf2Index, i);
        EltID idGen(isPreset ? elementPrstGen : elementInstGen, _sf2Index, i);
        EltID idMod(isPreset ? elementPrstMod : elementInstMod, _sf2Index, i);
        const QHash<int, int> &childIndexes = isPreset ? _instrumentIndexes : _sampleIndexes;
        const QList<int> divisions = _sm->getSiblings(idDivision);
        if (divisions.isEmpty() || !_sm->getSiblings(idGen).isEmpty() || !_sm->getSiblings(idMod).isEmpty() ||
            !_sm->getQstr(id, champ_unusedGenerators).isEmpty())
            addZone(id, idGen, idMod, childIndexes, level);
        idGen.typeElement = isPreset ? elementPrstInstGen : elementInstSmplGen;
        idMod.typeElement = isPreset ? elementPrstInstMod : elementInstSmplMod;
        foreach (int j, divisions)
        {
            idDivision.indexElt2 = idGen.indexElt2 = idMod.indexElt2 = j;
            addZone(idDivision, idGen, idMod, childIndexes, level);
        }
    }

    // Terminal records
    addHeader(isPreset ? "EOP" : "EOI", 0, 0, 0, 0, 0);
    add16(level.bags, level.generatorCount & 0xFFFF);
    add16(level.bags, level.modulatorCount & 0xFFFF);
    add16(level.extendedBags, level.generatorCount >> 16);
    add16(level.extendedBags, level.modulatorCount >> 16);
    level.generators.append(QByteArray(4, '\0'));
    level.modulators.append(QByteArray(10, '\0'));
    level.extendedModulators.append(QByteArray(16, '\0'));
    return level;
}

void OutputSfe::addZone(EltID id, EltID idGen, EltID idMod, const QHash<int, int> &childIndexes, Level &level)
{
    add16(level.bags, level.generatorCount & 0xFFFF);
    add16(level.bags, level.modulatorCount & 0xFFFF);
    add16(level.extendedBags, level.generatorCount >> 16);
    add16(level.extendedBags, level.modulatorCount >> 16);
    level.bagCount++;

    // First the key range, then the velocity range. The sample or the instrument is at the end.
    auto addGenerator = [&level](quint32 number, quint32 amount) {
        add16(level.generators, number);
        add16(level.generators, amount);
        level.generatorCount++;
    };
    const QList<int> attributes = _sm->getSiblings(idGen);
    for (int attribute : { champ_keyRange, champ_velRange })
        if (attributes.contains(attribute))
            addGenerator(static_cast<quint32>(attribute), _sm->get(id, static_cast<AttributeType>(attribute)).wValue);
    int childAttribute = -1;
    for (int attribute : attributes)
    {
        if (attribute == champ_keyRange || attribute == champ_velRange)
            continue;
        if (attribute == champ_sampleID || attribute == champ_instrument)
        {
            childAttribute = attribute;
            continue;
        }
        quint16 value = _sm->get(id, static_cast<AttributeType>(attribute)).wValue;
        if (attribute == champ_initialAttenuation) // In true centibels
            value = static_cast<quint16>(SfeRules::attenuationToSfe(static_cast<qint16>(value)));
        addGenerator(static_cast<quint32>(attribute), value);
    }

    // Generators of the original file that are not used
    foreach (QString text, _sm->getQstr(id, champ_unusedGenerators).split(" "))
    {
        const QStringList values = text.split(":");
        if (values.count() == 2)
            addGenerator(values[0].toUShort(), values[1].toUShort());
    }

    if (childAttribute != -1)
    {
        const int index = childIndexes.value(static_cast<int>(_sm->get(id, static_cast<AttributeType>(childAttribute)).dwValue), 0);
        if (index > 0xFFFF)
            addGenerator(childAttribute == champ_sampleID ? champ_sampleIDMSB : champ_instrumentMSB, static_cast<quint32>(index) >> 16);
        addGenerator(static_cast<quint32>(childAttribute), static_cast<quint32>(index) & 0xFFFF);
    }

    addModulators(idMod, level.modulators, level.extendedModulators, level.modulatorCount);
}

void OutputSfe::addModulators(EltID idMod, QByteArray &records, QByteArray &extendedRecords, quint32 &count)
{
    QList<ModulatorData> modulators;
    const QList<int> indexes = _sm->getSiblings(idMod);
    if (idMod.typeElement == elementSf2Mod)
        modulators = _sm->getDefaultModulators(_sf2Index); // The ones of the sf2 format if the soundfont does not have its own list
    else
    {
        foreach (int i, indexes)
        {
            idMod.indexMod = i;
            modulators << _sm->getModulator(idMod);
        }
    }

    for (const ModulatorData &modulator : modulators)
    {
        // Link to another modulator: index in the zone. If it is missing, it must not become a link to another one.
        quint32 destination = modulator.destOper;
        if (destination >= 32768)
        {
            const int target = static_cast<int>(indexes.indexOf(static_cast<int>(destination) - 32768));
            if (target >= 0)
                destination = 32768 + static_cast<quint32>(target);
            else if (static_cast<int>(destination) - 32768 < modulators.count())
                destination = 0xFFFF;
        }

        add16(records, modulator.srcOper.toWord());
        add16(records, destination);
        add16(records, static_cast<quint16>(modulator.amount));
        add16(records, modulator.amtSrcOper.toWord());
        add16(records, (static_cast<quint32>(modulator.transOper) & 0x7FFF) | (modulator.extension.isSet ? 0x8000 : 0));
        count++;
        if (modulator.extension.isSet)
        {
            add32(extendedRecords, modulator.srcOper.Type == typeCustom ? modulator.extension.srcCurve : 0);
            add32(extendedRecords, modulator.amtSrcOper.Type == typeCustom ? modulator.extension.amtSrcCurve : 0);
            add32(extendedRecords, modulator.extension.reserved[0]);
            add32(extendedRecords, modulator.extension.reserved[1]);
        }
    }
}
