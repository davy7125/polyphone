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

#ifndef ATTRIBUTETYPES_H
#define ATTRIBUTETYPES_H

#include <cstdint>
#include <cstring>
#include "modulatordata.h"

// Types of the soundfont format, shared by the synth and the editor

typedef enum
{
    champ_unknown = -1,
    champ_startAddrsOffset = 0,         // Start of generator fields
    champ_endAddrsOffset = 1,
    champ_startloopAddrsOffset = 2,
    champ_endloopAddrsOffset = 3,
    champ_startAddrsCoarseOffset = 4,
    champ_modLfoToPitch = 5,
    champ_vibLfoToPitch = 6,
    champ_modEnvToPitch = 7,
    champ_initialFilterFc = 8,
    champ_initialFilterQ = 9,
    champ_modLfoToFilterFc = 10,
    champ_modEnvToFilterFc = 11,
    champ_endAddrsCoarseOffset = 12,
    champ_modLfoToVolume = 13,
    champ_unused1 = 14,
    champ_chorusEffectsSend = 15,
    champ_reverbEffectsSend = 16,
    champ_pan = 17,
    champ_unused2 = 18,
    champ_unused3 = 19,
    champ_unused4 = 20,
    champ_delayModLFO = 21,
    champ_freqModLFO = 22,
    champ_delayVibLFO = 23,
    champ_freqVibLFO = 24,
    champ_delayModEnv = 25,
    champ_attackModEnv = 26,
    champ_holdModEnv = 27,
    champ_decayModEnv = 28,
    champ_sustainModEnv = 29,
    champ_releaseModEnv = 30,
    champ_keynumToModEnvHold = 31,
    champ_keynumToModEnvDecay = 32,
    champ_delayVolEnv = 33,
    champ_attackVolEnv = 34,
    champ_holdVolEnv = 35,
    champ_decayVolEnv = 36,
    champ_sustainVolEnv = 37,
    champ_releaseVolEnv = 38,
    champ_keynumToVolEnvHold = 39,
    champ_keynumToVolEnvDecay = 40,
    champ_instrument = 41,
    champ_reserved1 = 42,
    champ_keyRange = 43,
    champ_velRange = 44,
    champ_startloopAddrsCoarseOffset = 45,
    champ_keynum = 46,
    champ_velocity = 47,
    champ_initialAttenuation = 48,
    champ_reserved2 = 49,
    champ_endloopAddrsCoarseOffset = 50,
    champ_coarseTune = 51,
    champ_fineTune = 52,
    champ_sampleID = 53,
    champ_sampleModes = 54,
    champ_reserved3 = 55,
    champ_scaleTuning = 56,
    champ_exclusiveClass = 57,
    champ_overridingRootKey = 58,
    champ_unused5 = 59,
    champ_endOper = 60,

    champ_filterType = 61,              // Start of SFe generators
    champ_maxFilterFc = 62,
    champ_filterQOffset = 63,
    champ_vibLfoToFilterFc = 64,
    champ_vibLfoToVolume = 65,
    champ_modLfoToAmplitude = 66,
    champ_vibLfoToAmplitude = 67,
    champ_fadeModLFO = 68,
    champ_fadeVibLFO = 69,
    champ_modLfoWaveform = 70,
    champ_vibLfoWaveform = 71,
    champ_modLfoStartPhase = 72,
    champ_vibLfoStartPhase = 73,
    champ_modEnv2ToPitch = 74,
    champ_modEnv2ToFilterFc = 75,
    champ_delayModEnv2 = 76,
    champ_attackModEnv2 = 77,
    champ_holdModEnv2 = 78,
    champ_decayModEnv2 = 79,
    champ_sustainModEnv2 = 80,
    champ_releaseModEnv2 = 81,
    champ_keynumToModEnv2Hold = 82,
    champ_keynumToModEnv2Decay = 83,
    champ_decay2VolEnv = 84,
    champ_sustain2VolEnv = 85,
    champ_gain = 86,
    champ_delayVoice = 87,
    champ_ignoreNoteOff = 88,
    champ_variationEffectsSend = 89,
    champ_instrumentMSB = 90,           // Only in the files: the indexes have 32 bits in champ_instrument and champ_sampleID
    champ_sampleIDMSB = 91,

    champ_IFIL = 128,                   // Start of SF2 fields
    champ_IVER = 129,

    champ_bpsFile = 130,                // Start of sample fields
    champ_dwStart16 = 131,
    champ_dwStart24 = 132,
    champ_dwLength = 133,
    champ_dwStartLoop = 134,
    champ_dwEndLoop = 135,
    champ_dwSampleRate = 136,
    champ_byOriginalPitch = 137,
    champ_chPitchCorrection = 138,
    champ_wSampleLink = 139,            // 32 bits (dwValue), as the indexes of champ_instrument and champ_sampleID
    champ_sfSampleType = 140,

    champ_wPreset = 141,                // Start of preset fields
    champ_wBank = 142,
    champ_dwLibrary = 143,
    champ_dwGenre = 144,
    champ_dwMorphology = 145,

    champ_sfModSrcOper = 146,           // Start of modulator fields
    champ_sfModDestOper = 147,
    champ_modAmount = 148,
    champ_sfModAmtSrcOper = 149,
    champ_sfModTransOper = 150,
    champ_modExtended = 400,            // ModulatorData::Extension (SFe): isSet, then the other values (dwValue)
    champ_modSrcCurve = 401,
    champ_modAmtSrcCurve = 402,
    champ_modReserved1 = 403,
    champ_modReserved2 = 404,

    champ_indexMod = 152,               // Misc
    champ_son = 156,
    champ_wBpsInit = 157,
    champ_wBpsSave = 158,
    champ_wChannel = 159,   // current channel
    champ_wChannels = 160,  // nb canaux total
    champ_customDefaultMods = 161, // 1 if the soundfont has its own default modulators (sf2)

    champ_extendedLimits = 162, // 1 if the file of the soundfont uses the xdta list (sf2)
    champ_format = 151, // SoundfontFormat (sf2)

    champ_filenameInitial = 163,   // QString (sf2)
    champ_filenameForData = 164,
    champ_ISNG = 165,
    champ_IROM = 166,
    champ_ICRD = 167,
    champ_IENG = 168,
    champ_IPRD = 169,
    champ_ICOP = 170,
    champ_ICMT = 171,
    champ_ISFT = 172,
    champ_name = 173,                   // (sf2, smpl, inst et prst)
    champ_nameSort = 174,

    champ_sampleData = 200,             // QVector<float>
    champ_sampleRawData = 201,

    champ_pitchDefined = 300, // if pitch defined in a sample (wav)
    champ_mute = 301, // Divisions can be muted for testing purposes
    champ_alwaysPlayed = 302, // Instruments and presets can be played along for testing purposes
    champ_unusedGenerators = 304, // QString (divisions): generators of an SFe file that are kept but not used
    champ_curves = 305, // QString (sf2): custom curves of an SFe soundfont
    champ_sampleScale = 306, // Scale of the data of a sample (float in dwValue)
    champ_rawDataAvailable = 303 // Raw data (for example compressed data) is written in the source file
} AttributeType;

typedef enum: uint32_t // A file can contain any value
{
    linkInvalid = 0,
    monoSample = 1,
    rightSample = 2,
    leftSample = 4,
    linkedSample = 8,
    RomMonoSample = 0x8001,
    RomRightSample = 0x8002,
    RomLeftSample = 0x8004,
    RomLinkedSample = 0x8008
} SFSampleLink;

// Format of a soundfont. It is not deduced from the version "ifil": an SFe file is recognized by its form type.
typedef enum
{
    FORMAT_SF2 = 0,
    FORMAT_SF3 = 1, // As sf2, with samples that can be compressed with Ogg Vorbis
    FORMAT_SFE = 2
} SoundfontFormat;

// True if a preset having this bank (wBank) is a drum preset
// SFe has a flag for it (bit 7), that can be combined with any MSB and LSB. In sf2 and sf3 files only the bank 128 is for the
// drums.
inline bool isDrumBank(int bank, SoundfontFormat format)
{
    return format == FORMAT_SFE ? (bank & 0x80) != 0 : bank == 128;
}

typedef struct
{
    uint16_t wMajor;
    uint16_t wMinor;
} SfVersionTag;

typedef struct
{
    uint8_t byLo;
    uint8_t byHi;
} RangesType;

// Size of the arrays indexed by generator: sf2 generators until champ_endOper, then the ones of SFe (61 to 91) and of its
// proposed extensions (92 to 101)
const int GENERATOR_COUNT = 102;

union AttributeValue
{
    // Unsigned values
    uint8_t bValue;
    uint16_t wValue; // SFModulator data is also represented here
    uint32_t dwValue;

    // Signed values
    int8_t cValue;
    int16_t shValue;

    // Complex data
    RangesType rValue;
    SFModulator sfModValue;
    SfVersionTag sfVerValue;
    SFSampleLink sfLinkValue;
    SFTransform sfTransValue;

    AttributeValue() { memset(static_cast<void *>(this), 0, sizeof(AttributeValue)); }
};

#endif // ATTRIBUTETYPES_H
