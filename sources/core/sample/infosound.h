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

#ifndef INFOSOUND_H
#define INFOSOUND_H

#include <QtGlobal>
#include "sf2reader.h"

class InfoSound
{
public:
    InfoSound()
    {
        // Initialization
        reset();
    }

    void reset()
    {
        qwStart = 0;
        qwStart2 = 0;
        dwLength = 0;
        dwSampleRate = 0;
        wChannels = 0;
        wBpsFile = 0;
        wBpsSource = 0;
        loops.clear();
        dwRootKey = 60; // Middle C
        wChannel = 0;
        iFineTune = 0;
        pitchDefined = false;
        rawDataAvailable = false;
        isRom = false;
        dwRomStart = 0;
        dwRomLength = 0;
        container = Sf2Reader::ContainerInfo();
        dwContainerSize = 0;
        dwContainerLength = 0;
        isRateMissing = false;
    }

    quint64 qwStart; // Position in the file
    quint64 qwStart2; // for sf2 : 24-bit data are stored on 2 blocks
    quint32 dwLength;
    quint32 dwSampleRate;
    quint16 wChannels;
    quint16 wBpsFile; // number of bytes for a value
    quint16 wBpsSource; // Resolution of an audio file (wav, flac...), 0 if the data does not come from such a file
    QList<QPair<quint32, quint32> > loops;
    quint32 dwRootKey;
    quint16 wChannel;
    qint16 iFineTune; // from -100 (-1 semi tone) to 100 (+1 semi tone)
    bool pitchDefined;
    bool rawDataAvailable;
    bool isRom; // for sf2: original data in the ROM of a sound card
    quint32 dwRomStart; // Address in the ROM (number of values)
    quint32 dwRomLength;

    // For SFe: original data in a container, which is the raw data
    Sf2Reader::ContainerInfo container; // CONTAINER_NONE otherwise
    quint32 dwContainerSize; // In bytes
    quint32 dwContainerLength; // Number of values of the sample written in the file
    bool isRateMissing; // No sample rate in the file, the sample is silent until a sample rate is set
};

#endif // INFOSOUND_H
