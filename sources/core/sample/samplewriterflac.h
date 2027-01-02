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
#ifndef SAMPLEWRITERFLAC_H
#define SAMPLEWRITERFLAC_H

#include <QByteArray>

// FLAC stream with one channel, in memory (container of a sample in an SFe file)
class SampleWriterFlac
{
public:
    // 24 bits if is24Bits is true (data24, the 8 least significant bits, being possibly null), 16 bits otherwise. Silence if
    // data16 is null. Empty in case of error.
    static QByteArray encode(const qint16 * data16, const quint8 * data24, quint32 length, quint32 sampleRate, bool is24Bits);
};

#endif // SAMPLEWRITERFLAC_H
