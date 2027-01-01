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

#ifndef SFSIZE_H
#define SFSIZE_H

#include <QCoreApplication>
#include <QString>
#include <QStringList>
class SoundfontManager;

// Number of elements written in an sf2 or sf3 file, compared with the limits of the format.
// Divisions, parameters and modulators are referenced by 16-bit indexes. Beyond, the upper 16 bits are written in an xdta
// list, in the INFO part: the file is still in the sf2 format but the software ignoring this list reads it wrongly.
// https://github.com/spessasus/soundfont-proposals/blob/main/extended_limits.md
class SfSize
{
    Q_DECLARE_TR_FUNCTIONS(OutputSf)

public:
    // Maximum number of divisions, parameters or modulators without the xdta list: the index of the terminal record, that
    // follows the last one, is also written
    static const int MAX_INDEX = 0xFFFF;

    SfSize();
    SfSize(SoundfontManager * sm, int sf2Index);

    // True if the xdta list is necessary
    bool isExtended() const { return !getExtendedDetails().isEmpty(); }

    // What exceeds the 16-bit indexes, empty if there is nothing
    QStringList getExtendedDetails() const;

    // Error if the soundfont cannot be written, even with the xdta list, otherwise empty
    QString getError() const;

    // Explanation for the user if the xdta list is necessary, otherwise empty
    QString getWarning() const;

    // Global divisions included for the bags
    int prstBags, prstGens, prstMods;
    int instBags, instGens, instMods;
    int instruments, samples;
};

#endif // SFSIZE_H
