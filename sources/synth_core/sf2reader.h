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
**             Date: 01.01.2013                                           **
***************************************************************************/

#ifndef SF2READER_H
#define SF2READER_H

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include "attributetypes.h"
#include "sfecurve.h"

// Reading of the sf2, sf3 and SFe files without Qt, shared by the editor (InputParserSf and SampleReaderSf, building its model)
// and by the synth of a plugin (SynthSoundfontFile), so that a soundfont is read the same everywhere. The structure is
// read at once, the sample data afterwards (on demand in the editor).
// The reading is lenient: a file is refused only if its structure cannot be read, a sample whose data cannot be read is
// silent. The sizes read in a file are checked against its length before allocating (corrupted files).
class Sf2Reader
{
public:
    /// Source of the bytes

    class Source
    {
    public:
        virtual ~Source() {}
        virtual uint64_t getLength() = 0;

        // Bytes at a position, false if they cannot be all read
        virtual bool readAt(uint64_t position, void * data, uint64_t size) = 0;
    };

    // Bytes of a file
    class FileSource: public Source
    {
    public:
        explicit FileSource(const std::filesystem::path &filePath);
        bool isOpen() const { return _stream.is_open(); }
        uint64_t getLength() override { return _length; }
        bool readAt(uint64_t position, void * data, uint64_t size) override;

    private:
        std::ifstream _stream;
        uint64_t _length;
        uint64_t _streamPosition; // After the last reading, UINT64_MAX if unknown
    };

    // Bytes of the content of a file in memory (not copied)
    class MemorySource: public Source
    {
    public:
        MemorySource(const char * data, size_t length) : _data(data), _length(data == nullptr ? 0 : length) {}
        uint64_t getLength() override { return _length; }
        bool readAt(uint64_t position, void * data, uint64_t size) override;

    private:
        const char * _data;
        uint64_t _length;
    };

    /// Content

    // Way a sample is stored in an SFe file (see SampleContainer)
    enum ContainerType: uint8_t
    {
        CONTAINER_NONE = 0, // Not in an SFe file
        CONTAINER_WAV,
        CONTAINER_VORBIS,
        CONTAINER_FLAC,
        CONTAINER_UNKNOWN
    };

    struct ContainerInfo
    {
        ContainerType type = CONTAINER_NONE;
        bool isDecodable = false;
        bool isFloat = false;
        uint16_t channels = 0;
        uint16_t bits = 0; // 0 for Ogg Vorbis
        uint32_t sampleRate = 0; // Not used for playing the sample

        // The sample is silent otherwise
        bool isPlayable() const { return isDecodable && channels == 1; }
    };

    struct Sample
    {
        std::string name; // UTF-8
        uint32_t length; // Number of values, or of bytes of compressed data (sf3)
        uint32_t loopStart; // From the start of the sample
        uint32_t loopEnd;
        uint32_t sampleRate; // Never 0: replaced by the one of another sample or 44100 Hz (see isRateMissing for SFe)
        uint8_t originalPitch;
        int8_t correction;
        uint32_t sampleLink;
        SFSampleLink sampleType; // Without the bit 0x10 of the compressed samples, bit 0x8000 only if isRom
        bool isCompressed; // Ogg Vorbis data of an sf3 file
        uint64_t start16; // Position of the 16-bit data or of the compressed data in the file
        uint64_t start24; // Position of the 8 least significant bits of 24-bit data, 0 if there are none
        bool isRom; // Data in the ROM of a sound card, not in the file: silent, start16 and start24 are 0
        uint32_t romStart; // Address in the ROM (number of values), 0 if not in a ROM

        // SFe files
        ContainerInfo container; // At the position start16
        uint32_t containerSize = 0; // In bytes, 0 if the container is not in the file
        bool isRateMissing = false; // Sample rate of 0 in the file: the sample is silent
    };

    // Attributes as they are in a division of the editor, modulators numbered from 0 in each zone (for the links)
    struct Zone
    {
        Zone();
        void setGenerator(uint16_t oper, uint16_t amount);

        // Generators of an SFe file that are not used, in their order: unknown, or not allowed at this level
        struct Generator
        {
            uint16_t oper; // With the flag "required" (bit 15)
            uint16_t amount;
        };
        std::vector<Generator> unusedGenerators;

        // True if the zone must not be played: it has an unknown generator that is required (SFe)
        bool isIgnored = false;

        bool attributeSet[GENERATOR_COUNT];
        AttributeValue attributeValues[GENERATOR_COUNT];
        std::vector<ModulatorData> modulators;
    };

    // Instrument or preset: the zones without the generator of the element below (sample or instrument) are merged in
    // the global zone
    struct Element
    {
        std::string name; // UTF-8
        uint16_t preset = 0; // Presets only
        uint16_t bank = 0;
        uint32_t library = 0;
        uint32_t genre = 0;
        uint32_t morphology = 0;
        Zone globalZone;
        std::vector<Zone> zones;
    };

    // Error of a file in the SFe format where it cannot be opened yet: the windows of the editor and the plugin (the same
    // text is in the errors translated by the plugin)
    static const char * const ERROR_SFE;

    // Read the structure, false in case of error (see getError)
    bool read(Source &source);
    const std::string &getError() const { return _error; }

    // Texts of the INFO chunk in UTF-8 by name ("INAM", "ICMT", "isng"...), empty if missing
    std::string getInfo(const std::string &key) const;
    const std::map<std::string, std::string> &getInfos() const { return _infos; }

    // Format of the file, from its form type and its version
    SoundfontFormat getFormat() const { return _format; }

    // Version "ifil" or "iver", 0.0 if missing
    SfVersionTag getVersion(const std::string &key) const;

    // Custom curves of the modulators (SFe), some of them being possibly not valid
    const std::vector<SfeCurve> &getCurves() const { return _curves; }

    // What a file contains and that is not read, or not played (SFe)
    struct Warnings
    {
        int ignoredZones = 0; // Zones kept but not played, because of an unknown generator
        int removedZones = 0; // Zones without valid instrument or sample
        int silentSamples = 0; // Samples that cannot be decoded, or having no sample rate
        std::vector<std::string> unknownChunks; // Names of the chunks of the INFO list
    };
    const Warnings &getWarnings() const { return _warnings; }

    // Default modulators of the soundfont (DMOD chunk of the INFO list), replacing the ones of the sf2 format
    // Without the chunk the soundfont has none of its own. A chunk with no modulator means no default modulators.
    bool hasDefaultModulators() const { return _hasDefaultModulators; }
    const Zone &getDefaultModulators() const { return _defaultModulators; }

    // True if the file has a valid xdta list (in the INFO list), giving the upper 16 bits of the indexes of the divisions,
    // parameters and modulators: there can be more than 65535 of each. The names can have 40 characters.
    bool hasExtendedLimits() const { return _hasExtendedLimits; }

    // Type of the default modulator "velocity to filter cutoff" the soundfont has been made with (VelToFilterType, never
    // VEL_TO_FILTER_AUTO). The version of the file is not enough: almost all files are in version 2.01, whatever the
    // synthesizer. The zones replacing this modulator (mostly for disabling it) tell which one they expect.
    int getVelToFilterType() const;

    // True if the samples have 24 bits (sm24 chunk, or at least one container of an SFe file)
    bool has24BitSamples() const { return _sm24Offset > 0 || _has24BitContainers; }

    const std::vector<Sample> &getSamples() const { return _samples; }
    const std::vector<Element> &getInstruments() const { return _instruments; }
    const std::vector<Element> &getPresets() const { return _presets; }

    /// Sample data, read afterwards: arrays allocated with new [], deleted by the caller

    // Data not compressed: 16 bits, and the 8 least significant bits of 24-bit data if start24 is not 0. Both are null if
    // they cannot be all read.
    static void readData(Source &source, uint64_t start16, uint64_t start24, uint32_t length, int16_t * &data16,
                         uint8_t * &data24);

    // Compressed data of an sf3 file, null if it cannot be read
    static char * readCompressedData(Source &source, uint64_t start, uint32_t length);

    // Decompressed data (16 bits) and its length, null if the data cannot be decompressed
    static int16_t * decompress(const char * compressedData, uint32_t compressedLength, uint32_t &length);

    /// Text

    // True if the bytes are valid UTF-8, that QString::fromUtf8 reads without replacing anything: no isolated or missing
    // continuation byte, no overlong encoding, no surrogate, nothing above U+10FFFF (also used by the editor for the
    // texts of the other formats, through Utils::isValidUtf8)
    static bool isValidUtf8(const char * data, size_t length);

    // Text in UTF-8 whose invalid bytes are replaced by the character U+FFFD
    static std::string toValidUtf8(const std::string &text);

private:
    friend class SfeReader;

    class Cursor;
    struct Parts;

    bool readInfo(Cursor &cursor);
    bool readSdta(Cursor &cursor);
    bool readPdta(Cursor &cursor, Parts &parts);
    void createSamples(const Parts &parts);
    bool createElements(const Parts &parts, bool isPreset);

    std::string _error;
    uint64_t _infoSize = 0;
    std::map<std::string, std::string> _infos;
    std::map<std::string, SfVersionTag> _versions;
    SoundfontFormat _format = FORMAT_SF2;
    bool _hasDefaultModulators = false;
    Zone _defaultModulators; // Modulators only
    bool _hasExtendedLimits = false;
    std::vector<uint8_t> _xdta; // Chunks of the xdta list, kept until the pdta part is read
    bool _has24BitContainers = false;
    std::vector<SfeCurve> _curves;
    Warnings _warnings;
    uint64_t _smplOffset = 0; // Position of the 16-bit data from the beginning of sdta
    uint64_t _sm24Offset = 0; // Position of the 24-bit data from the beginning of sdta, 0 if there are none
    std::vector<Sample> _samples;
    std::vector<Element> _instruments;
    std::vector<Element> _presets;
};

#endif // SF2READER_H
