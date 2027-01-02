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

#ifndef SF2PDTAPART_PHDR_H
#define SF2PDTAPART_PHDR_H

#include "basetypes.h"
#include <QString>

class Sf2PdtaPart_phdr
{
public:
    Sf2PdtaPart_phdr();

    bool _isValid;

    QByteArray _name; // See Sf2PdtaPart::encode: the bytes after the 20 first ones are in the xdta list
    quint16Reversed _preset;
    quint16Reversed _bank;
    quint32 _pBagIndex; // Only the lower 16 bits are in pdta, the upper ones being in xdta
    quint32Reversed _library;
    quint32Reversed _genre;
    quint32Reversed _morphology;
};

// Extension methods for QDataStream to serialize
QDataStream & operator << (QDataStream &out, Sf2PdtaPart_phdr &phdr);

#endif // SF2PDTAPART_PHDR_H
