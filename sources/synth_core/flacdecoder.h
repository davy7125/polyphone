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

#ifndef FLACDECODER_H
#define FLACDECODER_H

#include <cstddef>
#include <cstdint>
#include <functional>

// Decoder of the native FLAC streams (RFC 9639) with one channel, for the samples of the SFe files. It is here because the
// plugin and the web player are not linked with a library reading FLAC.
class FlacDecoder
{
public:
    struct StreamInfo
    {
        uint32_t sampleRate = 0;
        uint16_t channels = 0;
        uint16_t bits = 0; // From 4 to 32
        uint64_t length = 0; // Number of values per channel, 0 if unknown
    };

    // Number of bytes at the beginning of a stream that are enough for the information about it
    static const size_t INFO_SIZE = 42;

    // Information about a stream, false if it does not begin as a FLAC stream
    static bool readInfo(const uint8_t * data, size_t size, StreamInfo &info);

    // Decode at most maxLength values of a stream having one channel, given by blocks with the resolution of the stream.
    // The decoding stops at the first corrupted frame. Number of values decoded.
    static uint64_t decode(const uint8_t * data, size_t size, uint64_t maxLength,
                           const std::function<void(const int32_t * values, uint32_t count)> &output);
};

#endif // FLACDECODER_H
