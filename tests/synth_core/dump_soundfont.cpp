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

// Write the content of a soundfont as read by Sf2Reader (sf2, sf3 or SFe) in JSON, for the tests of the reading.
// Usage: dump_soundfont <soundfont> [<file receiving the sample data, 32-bit floats>]

#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include "samplecontainer.h"
#include "sf2reader.h"

static std::string quote(const std::string &text)
{
    std::string result = "\"";
    char code[8];
    for (char c : text)
    {
        if (c == '"' || c == '\\' || static_cast<unsigned char>(c) < 0x20)
        {
            snprintf(code, sizeof(code), "\\u%04x", static_cast<unsigned char>(c));
            result += code;
        }
        else
            result += c;
    }
    return result + "\"";
}

static void writeZone(std::ostream &out, const Sf2Reader::Zone &zone)
{
    out << "{\"ignored\":" << (zone.isIgnored ? "true" : "false") << ",\"generators\":{";
    const char * separator = "";
    for (int i = 0; i < GENERATOR_COUNT; i++)
    {
        if (!zone.attributeSet[i])
            continue;
        const AttributeValue &value = zone.attributeValues[i];
        out << separator << "\"" << i << "\":";
        if (i == champ_keyRange || i == champ_velRange)
            out << "[" << static_cast<int>(value.rValue.byLo) << "," << static_cast<int>(value.rValue.byHi) << "]";
        else if (i == champ_instrument || i == champ_sampleID)
            out << value.dwValue;
        else
            out << value.shValue;
        separator = ",";
    }
    out << "},\"unused\":[";
    separator = "";
    for (const Sf2Reader::Zone::Generator &generator : zone.unusedGenerators)
    {
        out << separator << "[" << generator.oper << "," << generator.amount << "]";
        separator = ",";
    }
    out << "],\"modulators\":[";
    separator = "";
    for (const ModulatorData &modulator : zone.modulators)
    {
        out << separator << "{\"source\":" << modulator.srcOper.toWord() << ",\"destination\":" << modulator.destOper
            << ",\"amount\":" << modulator.amount << ",\"amountSource\":" << modulator.amtSrcOper.toWord()
            << ",\"transform\":" << static_cast<int>(modulator.transOper)
            << ",\"extended\":" << (modulator.extension.isSet ? "true" : "false")
            << ",\"curves\":[" << modulator.extension.srcCurve << "," << modulator.extension.amtSrcCurve << "]"
            << ",\"reserved\":[" << modulator.extension.reserved[0] << "," << modulator.extension.reserved[1] << "]}";
        separator = ",";
    }
    out << "]}";
}

static void writeElements(std::ostream &out, const std::vector<Sf2Reader::Element> &elements)
{
    const char * separator = "";
    for (const Sf2Reader::Element &element : elements)
    {
        out << separator << "\n{\"name\":" << quote(element.name) << ",\"preset\":" << element.preset << ",\"bank\":" << element.bank
            << ",\"global\":";
        writeZone(out, element.globalZone);
        out << ",\"zones\":[";
        separator = "";
        for (const Sf2Reader::Zone &zone : element.zones)
        {
            out << separator;
            writeZone(out, zone);
            separator = ",";
        }
        out << "]}";
        separator = ",";
    }
}

int main(int argc, char ** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <soundfont> [<sample data file>]\n", argv[0]);
        return 2;
    }
    Sf2Reader::FileSource source(argv[1]);
    Sf2Reader reader;
    if (!source.isOpen() || !reader.read(source))
    {
        printf("{\"error\":%s}\n", quote(source.isOpen() ? reader.getError() : "cannot open the file").c_str());
        return 1;
    }

    std::ostringstream out;
    out << "{\"format\":" << reader.getFormat() << ",\"version\":[" << reader.getVersion("ifil").wMajor << ","
        << reader.getVersion("ifil").wMinor << "],\"infos\":{";
    const char * separator = "";
    for (const auto &info : reader.getInfos())
    {
        out << separator << quote(info.first) << ":" << quote(info.second);
        separator = ",";
    }
    const Sf2Reader::Warnings &warnings = reader.getWarnings();
    out << "},\"warnings\":[" << warnings.ignoredZones << "," << warnings.removedZones << "," << warnings.silentSamples << ","
        << warnings.unknownChunks.size() << "],\"curves\":[";
    separator = "";
    for (const SfeCurve &curve : reader.getCurves())
    {
        out << separator << "{\"name\":" << quote(curve.name) << ",\"valid\":" << (curve.isValid() ? "true" : "false") << ",\"points\":[";
        separator = "";
        for (const SfeCurve::Point &point : curve.points)
        {
            out << separator << "[" << point.x << "," << point.y << "]";
            separator = ",";
        }
        out << "]}";
        separator = ",";
    }
    out << "],\"defaultModulators\":";
    writeZone(out, reader.getDefaultModulators());

    // Samples, decoded
    std::ofstream dataFile;
    if (argc > 2)
        dataFile.open(argv[2], std::ios::binary);
    out << ",\"samples\":[";
    separator = "";
    for (const Sf2Reader::Sample &sample : reader.getSamples())
    {
        uint32_t length = sample.length;
        int16_t * data16 = nullptr;
        uint8_t * data24 = nullptr;
        float scale = 1.0f;
        if (reader.getFormat() == FORMAT_SFE)
        {
            std::unique_ptr<char[]> container(Sf2Reader::readCompressedData(source, sample.start16, sample.containerSize));
            SampleContainer::decode(container.get(), sample.containerSize, length, data16, data24, scale);
        }
        else if (sample.isCompressed)
        {
            std::unique_ptr<char[]> data(Sf2Reader::readCompressedData(source, sample.start16, sample.length));
            data16 = Sf2Reader::decompress(data.get(), sample.length, length);
        }
        else
            Sf2Reader::readData(source, sample.start16, sample.start24, sample.length, data16, data24);
        std::unique_ptr<int16_t[]> owner16(data16);
        std::unique_ptr<uint8_t[]> owner24(data24);
        if (data16 == nullptr)
            length = 0;
        if (dataFile.is_open())
        {
            std::vector<float> values(length);
            for (uint32_t i = 0; i < length; i++)
                values[i] = static_cast<float>((data16[i] * 256 + (data24 == nullptr ? 0 : data24[i])) / 8388608.0 * scale);
            dataFile.write(reinterpret_cast<const char *>(values.data()), static_cast<std::streamsize>(length * sizeof(float)));
        }
        out << separator << "\n{\"name\":" << quote(sample.name) << ",\"length\":" << sample.length << ",\"decoded\":" << length
            << ",\"has24Bits\":" << (data24 != nullptr ? "true" : "false") << ",\"scale\":" << scale
            << ",\"loop\":[" << sample.loopStart << "," << sample.loopEnd << "],\"rate\":" << sample.sampleRate
            << ",\"rateMissing\":" << (sample.isRateMissing ? "true" : "false")
            << ",\"key\":" << static_cast<int>(sample.originalPitch) << ",\"correction\":" << static_cast<int>(sample.correction)
            << ",\"type\":" << static_cast<int>(sample.sampleType) << ",\"link\":" << sample.sampleLink
            << ",\"container\":{\"type\":" << static_cast<int>(sample.container.type) << ",\"channels\":" << sample.container.channels
            << ",\"bits\":" << sample.container.bits << ",\"rate\":" << sample.container.sampleRate
            << ",\"size\":" << sample.containerSize << "}}";
        separator = ",";
    }
    out << "],\"instruments\":[";
    writeElements(out, reader.getInstruments());
    out << "],\"presets\":[";
    writeElements(out, reader.getPresets());
    out << "]}";
    printf("%s\n", out.str().c_str());
    return 0;
}
