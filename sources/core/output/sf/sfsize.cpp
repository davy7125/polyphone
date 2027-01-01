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

#include "sfsize.h"
#include "soundfontmanager.h"

SfSize::SfSize() :
    prstBags(0), prstGens(0), prstMods(0),
    instBags(0), instGens(0), instMods(0),
    instruments(0), samples(0)
{}

SfSize::SfSize(SoundfontManager * sm, int sf2Index) : SfSize()
{
    auto getIndexes = [sm](EltID id) { return sm->getSiblings(id); };

    samples = getIndexes(EltID(elementSmpl, sf2Index)).count();

    foreach (int i, getIndexes(EltID(elementInst, sf2Index)))
    {
        instruments++;
        instBags++;
        instGens += getIndexes(EltID(elementInstGen, sf2Index, i)).count();
        instMods += getIndexes(EltID(elementInstMod, sf2Index, i)).count();
        foreach (int j, getIndexes(EltID(elementInstSmpl, sf2Index, i)))
        {
            instBags++;
            instGens += getIndexes(EltID(elementInstSmplGen, sf2Index, i, j)).count();
            instMods += getIndexes(EltID(elementInstSmplMod, sf2Index, i, j)).count();
        }
    }

    foreach (int i, getIndexes(EltID(elementPrst, sf2Index)))
    {
        prstBags++;
        prstGens += getIndexes(EltID(elementPrstGen, sf2Index, i)).count();
        prstMods += getIndexes(EltID(elementPrstMod, sf2Index, i)).count();
        foreach (int j, getIndexes(EltID(elementPrstInst, sf2Index, i)))
        {
            prstBags++;
            prstGens += getIndexes(EltID(elementPrstInstGen, sf2Index, i, j)).count();
            prstMods += getIndexes(EltID(elementPrstInstMod, sf2Index, i, j)).count();
        }
    }
}

QStringList SfSize::getExtendedDetails() const
{
    QStringList exceeded;
    if (prstBags > MAX_INDEX)
        exceeded << tr("%1 preset divisions, global divisions included (maximum: %2)").arg(prstBags).arg(int(MAX_INDEX));
    if (prstGens > MAX_INDEX)
        exceeded << tr("%1 preset parameters (maximum: %2)").arg(prstGens).arg(int(MAX_INDEX));
    if (prstMods > MAX_INDEX)
        exceeded << tr("%1 preset modulators (maximum: %2)").arg(prstMods).arg(int(MAX_INDEX));
    if (instBags > MAX_INDEX)
        exceeded << tr("%1 instrument divisions, global divisions included (maximum: %2)").arg(instBags).arg(int(MAX_INDEX));
    if (instGens > MAX_INDEX)
        exceeded << tr("%1 instrument parameters (maximum: %2)").arg(instGens).arg(int(MAX_INDEX));
    if (instMods > MAX_INDEX)
        exceeded << tr("%1 instrument modulators (maximum: %2)").arg(instMods).arg(int(MAX_INDEX));
    return exceeded;
}

QString SfSize::getError() const
{
    // The divisions reference the samples and the instruments with a 16-bit index, that xdta does not extend
    const int maxCount = MAX_INDEX + 1;
    QStringList exceeded;
    if (samples > maxCount)
        exceeded << tr("%1 samples (maximum: %2)").arg(samples).arg(maxCount);
    if (instruments > maxCount)
        exceeded << tr("%1 instruments (maximum: %2)").arg(instruments).arg(maxCount);
    if (exceeded.isEmpty())
        return "";
    return tr("the soundfont exceeds the limits of the sf2 format: %1").arg(exceeded.join("; "));
}

QString SfSize::getWarning() const
{
    QStringList exceeded = getExtendedDetails();
    if (exceeded.isEmpty())
        return "";
    return tr("The soundfont exceeds the limits of the sf2 format: %1.").arg(exceeded.join("; ")) + " " +
           tr("It is saved with the xdta extension: software that does not support it will read the file incorrectly.");
}
