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

#ifndef SFEPRESETS_H
#define SFEPRESETS_H

#include "imidivalues.h"
class ISynthSoundfont;
class ISynthInstPrst;

// Choice of the preset of an SFe soundfont for a program change (specification of SFe 4.0 section 11.2): the preset having the
// same bank and number, otherwise the closest one depending on the MIDI mode
class SfePresets
{
public:
    // Index of a preset, -1 only if there are no presets. The bank is the one of the files: MSB (bits 0 to 6), flag of the
    // drums (bit 7) and LSB (bits 8 to 14).
    static int find(ISynthSoundfont * soundfont, int bank, int program, MidiMode mode, int channel);

    // True for the presets with the flag of the drums, and for the XG drum kits (MSB 120 or 127) if the soundfont has XG drum
    // kits only in these banks
    static bool isDrum(ISynthSoundfont * soundfont, ISynthInstPrst * preset);

private:
    static bool hasXgDrums(ISynthSoundfont * soundfont);
};

#endif // SFEPRESETS_H
