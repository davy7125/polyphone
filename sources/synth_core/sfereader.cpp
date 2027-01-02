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

#include "sfereader.h"
#include <algorithm>
#include <cstring>
#include "samplecontainer.h"
#include "sferules.h"

static uint16_t getU16(const uint8_t * data)
{
    return static_cast<uint16_t>(data[0] | (data[1] << 8));
}

static uint32_t getU32(const uint8_t * data)
{
    return static_cast<uint32_t>(getU16(data)) | (static_cast<uint32_t>(getU16(data + 2)) << 16);
}

// Names of the chunks of pdta and xdta, in their order
static const char * const PARTS[9] = { "phdr", "pbag", "pmod", "pgen", "inst", "ibag", "imod", "igen", "shdr" };
static const size_t RECORD_SIZES[9] = { 38, 4, 10, 4, 22, 4, 10, 4, 46 };

SfeReader::SfeReader(Sf2Reader::Source &source, Sf2Reader &reader) :
    _source(source),
    _reader(reader),
    _is64Bits(false)
{}

bool SfeReader::Chunk::is(const char * name) const
{
    return memcmp(id, name, 4) == 0;
}

bool SfeReader::fail(const char * error)
{
    _reader._error = error;
    return false;
}

/// Chunks

bool SfeReader::readChunks(uint64_t position, uint64_t end, std::vector<Chunk> &chunks)
{
    // Name and size (32 or 64 bits), then the data and a pad byte after an odd size
    const uint64_t headerSize = _is64Bits ? 12 : 8;
    while (position < end)
    {
        uint8_t header[12];
        if (end - position < headerSize || !_source.readAt(position, header, headerSize))
            return false;
        Chunk chunk;
        memcpy(chunk.id, header, 4);
        memset(chunk.listType, 0, 4);
        chunk.size = getU32(header + 4);
        if (_is64Bits)
            chunk.size |= static_cast<uint64_t>(getU32(header + 8)) << 32;
        chunk.position = position + headerSize;
        if (chunk.size > end - chunk.position)
            return false;
        position = chunk.position + chunk.size;
        position += std::min(chunk.size % 2, end - position);
        if (chunk.is("LIST"))
        {
            if (chunk.size < 4 || !_source.readAt(chunk.position, chunk.listType, 4))
                return false;
            chunk.position += 4;
            chunk.size -= 4;
        }
        chunks.push_back(chunk);
    }
    return true;
}

bool SfeReader::readBytes(const Chunk &chunk, Bytes &data)
{
    // The size has been checked against the length of the file
    data.resize(static_cast<size_t>(chunk.size));
    return chunk.size == 0 || _source.readAt(chunk.position, data.data(), chunk.size);
}

/// Structure

bool SfeReader::read()
{
    // "RIFF" (or "RIFS" with 64-bit sizes), size, "SFe4"
    uint8_t header[16];
    if (!_source.readAt(0, header, 16))
        return fail("invalid header");
    _is64Bits = (memcmp(header, "RIFS", 4) == 0);
    const uint64_t headerSize = _is64Bits ? 12 : 8;
    uint64_t size = getU32(header + 4);
    if (_is64Bits)
        size |= static_cast<uint64_t>(getU32(header + 8)) << 32;
    if (memcmp(header + headerSize, "SFe4", 4) != 0)
        return fail("this version of the SFe format is not supported");
    if (size < 4 || size > _source.getLength() - headerSize)
        return fail("corrupted file (truncated)");

    std::vector<Chunk> lists;
    if (!readChunks(headerSize + 4, headerSize + size, lists))
        return fail("corrupted file (chunks)");
    const Chunk * info = nullptr, * sdta = nullptr, * pdta = nullptr;
    for (const Chunk &chunk : lists)
    {
        if (!chunk.is("LIST"))
            continue;
        if (info == nullptr && memcmp(chunk.listType, "INFO", 4) == 0)
            info = &chunk;
        else if (sdta == nullptr && memcmp(chunk.listType, "sdta", 4) == 0)
            sdta = &chunk;
        else if (pdta == nullptr && memcmp(chunk.listType, "pdta", 4) == 0)
            pdta = &chunk;
    }
    if (info == nullptr || sdta == nullptr || pdta == nullptr)
        return fail("corrupted file (missing part)");

    if (!readInfo(*info))
        return false;

    // Sample data: only the chunk smpl, which can be missing if there is no sample
    std::vector<Chunk> sdtaChunks;
    if (!readChunks(sdta->position, sdta->position + sdta->size, sdtaChunks))
        return fail("corrupted file (sdta)");
    _smpl.position = 0;
    _smpl.size = 0;
    for (const Chunk &chunk : sdtaChunks)
    {
        if (chunk.is("smpl"))
        {
            _smpl = chunk;
            break;
        }
    }
    return readPdta(*pdta);
}

bool SfeReader::readInfo(const Chunk &info)
{
    std::vector<Chunk> chunks;
    if (!readChunks(info.position, info.position + info.size, chunks))
        return fail("corrupted file (INFO)");

    int dmodCount = 0, xmodCount = 0, curvCount = 0, xdtaCount = 0;
    bool hasVersion = false;
    Bytes data, dmod, xmod;
    for (const Chunk &chunk : chunks)
    {
        if (chunk.is("LIST"))
        {
            if (memcmp(chunk.listType, "xdta", 4) != 0)
            {
                _reader._warnings.unknownChunks.push_back(std::string(chunk.listType, 4));
                continue;
            }
            xdtaCount++;
            _xdta.clear();
            if (!readChunks(chunk.position, chunk.position + chunk.size, _xdta))
                return fail("corrupted file (xdta)");
            continue;
        }

        // ROM name and version: ignored, there are no samples in a ROM
        if (chunk.is("irom") || chunk.is("iver"))
            continue;

        if (chunk.is("ifil"))
        {
            uint8_t version[4];
            if (chunk.size < 4 || !_source.readAt(chunk.position, version, 4))
                return fail("corrupted file (ifil)");
            if (!hasVersion)
                _reader._versions["ifil"] = { getU16(version), getU16(version + 2) };
            hasVersion = true;
            continue;
        }

        static const char * const TEXTS[] = { "isng", "INAM", "ICRD", "IENG", "IPRD", "ICOP", "ICMT", "ISFT" };
        const bool isText = std::any_of(std::begin(TEXTS), std::end(TEXTS), [&chunk](const char * name) { return chunk.is(name); });
        const bool isDmod = chunk.is("DMOD"), isXmod = chunk.is("XMOD"), isCurv = chunk.is("CURV");
        if (!isText && !isDmod && !isXmod && !isCurv)
        {
            _reader._warnings.unknownChunks.push_back(std::string(chunk.id, 4));
            continue;
        }

        if (!readBytes(chunk, data))
            return fail("corrupted file (INFO)");
        if (isText)
            _reader._infos[std::string(chunk.id, 4)] = readText(data.data(), data.size());
        else if (isDmod)
        {
            dmodCount++;
            dmod.swap(data);
        }
        else if (isXmod)
        {
            xmodCount++;
            xmod.swap(data);
        }
        else
        {
            curvCount++;
            if (!readCurves(data))
                return fail("corrupted file (CURV)");
        }
    }

    if (!hasVersion || _reader._versions["ifil"].wMajor != 4)
        return fail("this version of the SFe format is not supported");
    if (dmodCount > 1 || xmodCount > 1 || curvCount > 1 || xdtaCount > 1)
        return fail("corrupted file (several DMOD, XMOD, CURV or xdta)");
    if (dmodCount == 0)
        return fail("corrupted file (no default modulators)");
    if (dmod.size() % 10 != 0)
        return fail("corrupted file (DMOD)");
    if (xdtaCount == 0)
        return fail("corrupted file (no xdta)");

    // Default modulators
    _reader._hasDefaultModulators = true;
    _reader._defaultModulators.modulators = readModulators(dmod, xmod);
    for (size_t i = 0; i < _reader._defaultModulators.modulators.size(); i++)
        _reader._defaultModulators.modulators[i].index = static_cast<uint16_t>(i);
    return true;
}

bool SfeReader::readCurves(const Bytes &data)
{
    // Number of curves, then for each one its name (40 bytes), its number of points and the points. Nothing must follow.
    if (data.size() < 4)
        return false;
    const uint32_t count = getU32(data.data());
    size_t position = 4;
    for (uint32_t i = 0; i < count; i++)
    {
        if (data.size() - position < 42)
            return false;
        SfeCurve curve;
        curve.name = readText(&data[position], 40);
        const size_t pointCount = getU16(&data[position + 40]);
        position += 42;
        if (data.size() - position < 4 * pointCount)
            return false;
        for (size_t j = 0; j < pointCount; j++)
            curve.points.push_back({ getU16(&data[position + 4 * j]), getU16(&data[position + 4 * j + 2]) });
        position += 4 * pointCount;
        _reader._curves.push_back(curve);
    }
    return position == data.size();
}

std::vector<ModulatorData> SfeReader::readModulators(const Bytes &records, const Bytes &extendedRecords)
{
    std::vector<ModulatorData> modulators;
    size_t extendedCount = 0;
    for (size_t position = 0; position + 20 <= records.size(); position += 10) // The last record is not a modulator
    {
        const uint8_t * record = &records[position];
        ModulatorData modulator;
        SFModulator * sources[2] = { &modulator.srcOper, &modulator.amtSrcOper };
        const uint16_t values[2] = { getU16(record), getU16(record + 6) };
        for (int i = 0; i < 2; i++)
        {
            sources[i]->Type = static_cast<uint8_t>(values[i] >> 10);
            sources[i]->isBipolar = ((values[i] >> 9) & 1) != 0;
            sources[i]->isDescending = ((values[i] >> 8) & 1) != 0;
            sources[i]->CC = ((values[i] >> 7) & 1) != 0;
            sources[i]->Index = values[i] & 0x7F;
        }
        modulator.destOper = getU16(record + 2);
        modulator.amount = static_cast<int16_t>(getU16(record + 4));
        const uint16_t transform = getU16(record + 8);
        modulator.transOper = static_cast<SFTransform>(transform & 0x7FFF);
        modulator.extension.isSet = (transform & 0x8000) != 0;
        if (modulator.extension.isSet)
            extendedCount++;
        else
        {
            // A custom curve cannot be known without extended record
            if (modulator.srcOper.Type == typeCustom)
                modulator.extension.srcCurve = ModulatorData::Extension::NO_CURVE;
            if (modulator.amtSrcOper.Type == typeCustom)
                modulator.extension.amtSrcCurve = ModulatorData::Extension::NO_CURVE;
        }
        modulators.push_back(modulator);
    }

    // One extended record for each modulator having the flag, and a terminal one: otherwise none of them can be used
    const bool isMatching = (extendedRecords.size() % 16 == 0 && extendedRecords.size() / 16 == extendedCount + 1);
    size_t position = 0;
    for (ModulatorData &modulator : modulators)
    {
        if (!modulator.extension.isSet)
            continue;
        if (!isMatching)
        {
            modulator.extension.srcCurve = modulator.extension.amtSrcCurve = ModulatorData::Extension::NO_CURVE;
            continue;
        }
        modulator.extension.srcCurve = getU32(&extendedRecords[position]);
        modulator.extension.amtSrcCurve = getU32(&extendedRecords[position + 4]);
        modulator.extension.reserved[0] = getU32(&extendedRecords[position + 8]);
        modulator.extension.reserved[1] = getU32(&extendedRecords[position + 12]);
        position += 16;
    }
    return modulators;
}

/// Hydra

bool SfeReader::readPdta(const Chunk &pdta)
{
    // Same nine chunks in pdta and in xdta, in the same order
    std::vector<Chunk> chunks;
    if (!readChunks(pdta.position, pdta.position + pdta.size, chunks) || chunks.size() < 9)
        return fail("corrupted file (pdta)");
    if (_xdta.size() < 9)
        return fail("corrupted file (xdta)");
    Bytes data[9], extendedData[9];
    for (int i = 0; i < 9; i++)
    {
        const size_t index = static_cast<size_t>(i);
        if (!chunks[index].is(PARTS[i]) || chunks[index].size % RECORD_SIZES[i] != 0 || chunks[index].size < RECORD_SIZES[i] ||
            !readBytes(chunks[index], data[i]))
            return fail("corrupted file (pdta)");
        const bool isComplete = (i != 2 && i != 3 && i != 6 && i != 7); // One record for each one of pdta
        if (!_xdta[index].is(PARTS[i]) || (isComplete && _xdta[index].size != chunks[index].size))
            return fail("corrupted file (xdta)");
        if (i != 3 && i != 7 && !readBytes(_xdta[index], extendedData[i])) // Nothing to read for the generators
            return fail("corrupted file (xdta)");
    }

    readSamples(data[8], extendedData[8]);
    Level presets, instruments;
    if (!readLevel(data, extendedData, 38, presets) || !readLevel(data + 4, extendedData + 4, 22, instruments))
        return fail("corrupted file (invalid index)");
    createElements(instruments, false);
    createElements(presets, true);
    return true;
}

bool SfeReader::readLevel(const Bytes * pdta, const Bytes * xdta, size_t headerSize, Level &level)
{
    // Headers, the last one being terminal
    const size_t indexOffset = (headerSize == 38 ? 24 : 20);
    for (size_t position = 0; position < pdta[0].size(); position += headerSize)
    {
        const uint8_t * record = &pdta[0][position];
        const uint8_t * extended = &xdta[0][position];
        Header header;
        header.name = readName(record, extended);
        header.bagIndex = getU16(record + indexOffset) | (static_cast<uint32_t>(getU16(extended + indexOffset)) << 16);
        if (headerSize == 38)
        {
            header.preset = getU16(record + 20);
            header.bank = getU16(record + 22) & 0x7FFF;
            header.library = getU32(record + 26);
            header.genre = getU32(record + 30);
            header.morphology = getU32(record + 34);
        }
        level.headers.push_back(header);
    }

    // Bags
    for (size_t position = 0; position < pdta[1].size(); position += 4)
        level.bags.push_back({ getU16(&pdta[1][position]) | (static_cast<uint32_t>(getU16(&xdta[1][position])) << 16),
                               getU16(&pdta[1][position + 2]) | (static_cast<uint32_t>(getU16(&xdta[1][position + 2])) << 16) });

    level.modulators = readModulators(pdta[2], xdta[2]);
    for (size_t position = 0; position + 8 <= pdta[3].size(); position += 4) // Without the terminal record
        level.generators.push_back({ getU16(&pdta[3][position]), getU16(&pdta[3][position + 2]) });

    // The indexes never decrease and stay in the chunks
    for (size_t i = 0; i < level.headers.size(); i++)
        if (level.headers[i].bagIndex >= level.bags.size() || (i > 0 && level.headers[i].bagIndex < level.headers[i - 1].bagIndex))
            return false;
    for (size_t i = 0; i < level.bags.size(); i++)
        if (level.bags[i].first > level.generators.size() || level.bags[i].second > level.modulators.size() ||
            (i > 0 && (level.bags[i].first < level.bags[i - 1].first || level.bags[i].second < level.bags[i - 1].second)))
            return false;
    return true;
}

void SfeReader::readSamples(const Bytes &pdta, const Bytes &xdta)
{
    for (size_t position = 0; position + 2 * 46 <= pdta.size(); position += 46) // Without the terminal record
    {
        const uint8_t * record = &pdta[position];
        const uint8_t * extended = &xdta[position];
        _reader._samples.emplace_back();
        Sf2Reader::Sample &sample = _reader._samples.back();
        sample.name = readName(record, extended);

        // Position of the container in the chunk smpl
        const uint64_t start = getU32(record + 20) | (static_cast<uint64_t>(getU32(extended + 20)) << 32);
        const uint64_t end = getU32(record + 24) | (static_cast<uint64_t>(getU32(extended + 24)) << 32);
        sample.start16 = 0;
        sample.start24 = 0;
        if (start < end && end <= _smpl.size && end - start <= UINT32_MAX)
        {
            sample.start16 = _smpl.position + start;
            sample.containerSize = static_cast<uint32_t>(end - start);
            sample.container = SampleContainer::readInfo(_source, sample.start16, sample.containerSize);
        }
        else
            sample.container.type = Sf2Reader::CONTAINER_UNKNOWN;
        if (sample.container.isPlayable() && sample.container.bits > 16)
            _reader._has24BitContainers = true;

        // Loop from the start of the sample, length in xdta instead of the sample rate
        sample.loopStart = getU32(record + 28);
        sample.loopEnd = getU32(record + 32);
        sample.sampleRate = getU32(record + 36);
        sample.length = getU32(extended + 36);
        if (sample.sampleRate == 0)
        {
            sample.isRateMissing = true;
            sample.sampleRate = sample.container.sampleRate > 0 ? sample.container.sampleRate : 44100;
        }
        if (sample.isRateMissing || !sample.container.isPlayable())
            _reader._warnings.silentSamples++;

        sample.originalPitch = record[40];
        sample.correction = static_cast<int8_t>(record[41]);
        sample.sampleLink = std::min<uint32_t>(getU16(record + 42) | (static_cast<uint32_t>(getU16(extended + 42)) << 16), INT32_MAX);
        sample.sampleType = static_cast<SFSampleLink>(getU16(record + 44) & ~0x8010);
        sample.isCompressed = false;
        sample.isRom = false;
        sample.romStart = 0;
    }
}

void SfeReader::createElements(const Level &level, bool isPreset)
{
    const int child = isPreset ? champ_instrument : champ_sampleID;
    const int childMsb = isPreset ? champ_instrumentMSB : champ_sampleIDMSB;
    const size_t childCount = isPreset ? _reader._instruments.size() : _reader._samples.size();
    std::vector<Sf2Reader::Element> &elements = isPreset ? _reader._presets : _reader._instruments;

    for (size_t i = 0; i + 1 < level.headers.size(); i++)
    {
        const Header &header = level.headers[i];
        elements.emplace_back();
        Sf2Reader::Element &element = elements.back();
        element.name = header.name;
        element.preset = header.preset;
        element.bank = header.bank;
        element.library = header.library;
        element.genre = header.genre;
        element.morphology = header.morphology;

        for (uint32_t bag = header.bagIndex; bag < level.headers[i + 1].bagIndex; bag++)
        {
            // Generators until the index of the instrument or of the sample, what follows being ignored
            const uint32_t firstGenerator = level.bags[bag].first;
            uint32_t endGenerator = level.bags[bag + 1].first;
            uint32_t childPosition = firstGenerator;
            while (childPosition < endGenerator && (level.generators[childPosition].oper & 0x7FFF) != child)
                childPosition++;
            const bool isGlobal = (childPosition == endGenerator);
            const uint32_t firstModulator = level.bags[bag].second, endModulator = level.bags[bag + 1].second;

            Sf2Reader::Zone * zone;
            if (isGlobal)
            {
                // Global zone: only the first one
                if (bag != header.bagIndex)
                {
                    if (endGenerator > firstGenerator || endModulator > firstModulator)
                        _reader._warnings.removedZones++;
                    continue;
                }
                zone = &element.globalZone;
            }
            else
            {
                // Index, with its upper 16 bits in the previous generator
                uint32_t index = level.generators[childPosition].amount;
                if (childPosition > firstGenerator && (level.generators[childPosition - 1].oper & 0x7FFF) == childMsb)
                    index |= static_cast<uint32_t>(level.generators[childPosition - 1].amount) << 16;
                if (index >= childCount)
                {
                    _reader._warnings.removedZones++;
                    continue;
                }
                element.zones.emplace_back();
                zone = &element.zones.back();
                zone->attributeSet[child] = true;
                zone->attributeValues[child].dwValue = index;
                endGenerator = childPosition;
            }

            for (uint32_t j = firstGenerator; j < endGenerator; j++)
            {
                const Sf2Reader::Zone::Generator &generator = level.generators[j];
                const int oper = generator.oper & 0x7FFF;
                if (oper == champ_instrumentMSB || oper == champ_sampleIDMSB || oper == champ_instrument || oper == champ_sampleID)
                    continue; // Nothing to keep: at the wrong place
                if (!SfeRules::isGenerator(oper))
                {
                    zone->unusedGenerators.push_back(generator);
                    if (generator.oper & SfeRules::FLAG_REQUIRED)
                        zone->isIgnored = true;
                }
                else if (isPreset && SfeRules::isInstrumentOnly(oper))
                    zone->unusedGenerators.push_back({ static_cast<uint16_t>(oper), generator.amount }); // The flag has no effect
                else if (oper == champ_initialAttenuation)
                    zone->setGenerator(static_cast<uint16_t>(oper),
                                       static_cast<uint16_t>(SfeRules::attenuationFromSfe(static_cast<int16_t>(generator.amount))));
                else
                    zone->setGenerator(static_cast<uint16_t>(oper), generator.amount);
            }

            for (uint32_t j = firstModulator; j < endModulator; j++)
            {
                zone->modulators.push_back(level.modulators[j]);
                zone->modulators.back().index = static_cast<uint16_t>(j - firstModulator);
            }
        }

        // An ignored global zone makes all the zones ignored
        for (Sf2Reader::Zone &zone : element.zones)
        {
            zone.isIgnored = zone.isIgnored || element.globalZone.isIgnored;
            if (zone.isIgnored)
                _reader._warnings.ignoredZones++;
        }
    }
}

/// Text

std::string SfeReader::readText(const uint8_t * data, size_t size)
{
    return Sf2Reader::toValidUtf8(std::string(data, std::find(data, data + size, 0)));
}

std::string SfeReader::readName(const uint8_t * pdta, const uint8_t * xdta)
{
    // Both halves are joined before the text is decoded: a character can be cut
    std::string name(pdta, std::find(pdta, pdta + 20, 0));
    if (name.size() == 20)
        name.append(xdta, std::find(xdta, xdta + 20, 0));
    name = Sf2Reader::toValidUtf8(name);

    // Without the spaces around, as for the names of the sf2 files
    const char * const SPACES = " \t\n\v\f\r";
    const size_t first = name.find_first_not_of(SPACES);
    return first == std::string::npos ? "" : name.substr(first, name.find_last_not_of(SPACES) - first + 1);
}
