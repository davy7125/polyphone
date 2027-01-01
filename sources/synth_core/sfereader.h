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

#ifndef SFEREADER_H
#define SFEREADER_H

#include <cstdint>
#include <vector>
#include "sf2reader.h"

// Reading of the structure of an SFe file (specification of spessasynth_sfe: SFe 4.0), for Sf2Reader. The form of the file is
// the one of an sf2 file, with more rules: a file that does not follow them is refused.
class SfeReader
{
public:
    SfeReader(Sf2Reader::Source &source, Sf2Reader &reader);

    // Fill the reader, false in case of error
    bool read();

private:
    // Chunk in the file, its data being read only if necessary
    struct Chunk
    {
        char id[4];
        char listType[4]; // For "LIST"
        uint64_t position; // Of the data, after the type of a list
        uint64_t size;
        bool is(const char * name) const;
    };

    struct Header // Preset or instrument
    {
        std::string name;
        uint16_t preset = 0;
        uint16_t bank = 0;
        uint32_t library = 0;
        uint32_t genre = 0;
        uint32_t morphology = 0;
        uint32_t bagIndex = 0;
    };

    struct Level // Part of pdta for the presets or the instruments
    {
        std::vector<Header> headers;
        std::vector<std::pair<uint32_t, uint32_t>> bags; // Indexes of the first generator and of the first modulator
        std::vector<ModulatorData> modulators; // Without the terminal record
        std::vector<Sf2Reader::Zone::Generator> generators;
    };

    typedef std::vector<uint8_t> Bytes;

    bool fail(const char * error);

    // Chunks from a position to an end, false if one of them goes beyond the end
    bool readChunks(uint64_t position, uint64_t end, std::vector<Chunk> &chunks);
    bool readBytes(const Chunk &chunk, Bytes &data);

    bool readInfo(const Chunk &info);
    bool readCurves(const Bytes &data);
    bool readPdta(const Chunk &pdta);
    bool readLevel(const Bytes * pdta, const Bytes * xdta, size_t headerSize, Level &level);
    void readSamples(const Bytes &pdta, const Bytes &xdta);
    void createElements(const Level &level, bool isPreset);

    // Modulators with their extended records, the terminal record of each part being ignored
    static std::vector<ModulatorData> readModulators(const Bytes &records, const Bytes &extendedRecords);

    // Text until the first byte 0, name continued in xdta if it fills the field of pdta
    static std::string readText(const uint8_t * data, size_t size);
    static std::string readName(const uint8_t * pdta, const uint8_t * xdta);

    Sf2Reader::Source &_source;
    Sf2Reader &_reader;
    bool _is64Bits;
    Chunk _smpl; // Sample data
    std::vector<Chunk> _xdta;
};

#endif // SFEREADER_H
