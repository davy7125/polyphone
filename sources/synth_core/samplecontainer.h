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

#ifndef SAMPLECONTAINER_H
#define SAMPLECONTAINER_H

#include <cstdint>
#include "sf2reader.h"

// Samples of the SFe files: each one is a complete audio file (container) in the smpl chunk. WAV, Ogg Vorbis and FLAC are
// decoded, with one channel.
class SampleContainer
{
public:
    // Information about a container, from the beginning of its data (or its chunks for a WAV)
    static Sf2Reader::ContainerInfo readInfo(Sf2Reader::Source &source, uint64_t position, uint32_t size);

    // Decode a container into the number of values of the sample, the missing ones being 0: arrays allocated with new [],
    // deleted by the caller. The 8 least significant bits (data24) are null if the container does not have more than 16
    // bits. The values beyond -1 and 1 of the floating point containers are kept: the data is divided by a scale, that is 1
    // otherwise.
    // The length is limited if too many values are missing (see MAX_MISSING_LENGTH).
    // False if the container cannot be decoded: the sample is silent, both arrays are null.
    static bool decode(const char * data, uint32_t size, uint32_t &length, int16_t * &data16, uint8_t * &data24, float &scale);

private:
    // Silence added at the end of a sample shorter than its length, at most (10 minutes at 48 kHz): the length is read in the
    // file and can be anything up to 4294967295
    static const uint32_t MAX_MISSING_LENGTH = 28800000;
};

#endif // SAMPLECONTAINER_H
