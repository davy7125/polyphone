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

#include "sfepresets.h"
#include <algorithm>
#include "isynthsoundfont.h"

static bool isXgDrumBank(int msb)
{
    return msb == 120 || msb == 127;
}

bool SfePresets::hasXgDrums(ISynthSoundfont * soundfont)
{
    // At least one preset in the banks of the XG drum kits, all of them having the number of an XG drum kit: many soundfonts
    // have other presets in the bank 127 (Roland MT-32)
    bool result = false;
    for (int i = 0; i < soundfont->getPresetCount(); i++)
    {
        ISynthInstPrst * preset = soundfont->getPresetAt(i);
        if (!preset->isPlayable() || !isXgDrumBank(preset->getBankNumber() & 0x7F))
            continue;
        const int number = preset->getPresetNumber();
        const bool isKit = number <= 9 || number == 16 || number == 17 || (number >= 24 && number <= 33) || number == 40 || number == 41 ||
                           number == 48 || (number >= 56 && number <= 58) || (number >= 64 && number <= 66) || number == 126 || number == 127;
        if (!isKit)
            return false;
        result = true;
    }
    return result;
}

bool SfePresets::isDrum(ISynthSoundfont * soundfont, ISynthInstPrst * preset)
{
    if (soundfont == nullptr || preset == nullptr)
        return false;
    const int bank = preset->getBankNumber();
    return (bank & 0x80) != 0 || (isXgDrumBank(bank & 0x7F) && hasXgDrums(soundfont));
}

namespace
{
struct Candidate
{
    int number, msb, lsb;
    bool isGsDrum, isXgDrum;
    bool isDrum() const { return isGsDrum || isXgDrum; }
};
}

// Index of the first preset matching a condition: by number, MSB then LSB, the ones having the flag of the drums after the others.
// No memory is allocated (audio thread).
template<class Condition>
static int findFirst(ISynthSoundfont * soundfont, bool withXgDrums, Condition condition)
{
    int result = -1, resultOrder = 0;
    for (int i = 0; i < soundfont->getPresetCount(); i++)
    {
        ISynthInstPrst * preset = soundfont->getPresetAt(i);
        if (!preset->isPlayable())
            continue;
        const int bank = preset->getBankNumber();
        Candidate candidate;
        candidate.number = preset->getPresetNumber();
        candidate.msb = bank & 0x7F;
        candidate.lsb = (bank >> 8) & 0x7F;
        candidate.isGsDrum = (bank & 0x80) != 0;
        candidate.isXgDrum = !candidate.isGsDrum && isXgDrumBank(candidate.msb) && withXgDrums;
        const int order = (candidate.isGsDrum ? 1 << 22 : 0) | (candidate.number << 14) | (candidate.msb << 7) | candidate.lsb;
        if ((result == -1 || order < resultOrder) && condition(candidate))
        {
            result = preset->getIndex();
            resultOrder = order;
        }
    }
    return result;
}

int SfePresets::find(ISynthSoundfont * soundfont, int bank, int program, MidiMode mode, int channel)
{
    int msb = bank & 0x7F, lsb = (bank >> 8) & 0x7F;
    bool isDrumRequested = (bank & 0x80) != 0;
    const bool isGs = (mode == MIDI_MODE_GM || mode == MIDI_MODE_GS);
    if (!isGs && isDrumRequested)
    {
        // The flag is not used in XG and GM2
        isDrumRequested = false;
        lsb = 0;
        msb = (mode == MIDI_MODE_XG ? 127 : 120);
    }

    // The first condition that is met by a preset gives the result
    const bool withXgDrums = hasXgDrums(soundfont);
    int index = -1;
    auto search = [&index, soundfont, withXgDrums](auto condition) {
        if (index == -1)
            index = findFirst(soundfont, withXgDrums, condition);
    };

    // Same preset
    search([&](const Candidate &c) {
        return c.number == program && c.msb == msb && c.lsb == lsb && c.isGsDrum == isDrumRequested &&
               (isGs || !isXgDrumBank(msb) || c.isXgDrum);
    });
    if (index != -1)
        return index;

    if (isDrumRequested)
    {
        search([&](const Candidate &c) { return c.isGsDrum && c.number == program && c.lsb == lsb; });
        search([&](const Candidate &c) { return c.isGsDrum && c.number == program; });
        search([&](const Candidate &c) { return c.isDrum() && c.number == program && (program < 49 || c.msb == 120); });
        search([](const Candidate &c) { return c.isGsDrum; });
        search([](const Candidate &c) { return c.isDrum(); });
    }
    else if (!isGs && (isXgDrumBank(msb) || (mode == MIDI_MODE_XG && channel == 9 && msb == 126)))
    {
        search([&](const Candidate &c) { return c.isXgDrum && c.number == program; });
        search([&](const Candidate &c) { return c.isDrum() && c.number == program && (program < 49 || mode == MIDI_MODE_GM2); });
        search([](const Candidate &c) { return c.isXgDrum; });
        search([](const Candidate &c) { return c.isDrum(); });
    }
    else
    {
        // Melodic presets having the same number
        auto isMelodic = [program](const Candidate &c) { return !c.isDrum() && c.number == program; };
        if (isGs)
        {
            search([&](const Candidate &c) { return isMelodic(c) && c.msb == 0 && c.lsb == lsb; });
            search([&](const Candidate &c) { return isMelodic(c) && c.msb == msb; });
        }
        else
        {
            // Variation stored with its LSB as MSB (soundfont converted from sf2)
            if (msb == 0 && lsb != 48 && lsb != 64 && lsb != 126 &&
                findFirst(soundfont, withXgDrums, [&](const Candidate &c) { return isMelodic(c) && c.msb == 0 && c.lsb != 0; }) == -1)
                search([&](const Candidate &c) { return isMelodic(c) && c.msb == lsb && c.lsb == 0; });
            if (msb == 64 || msb == 126)
                search([&](const Candidate &c) { return isMelodic(c) && c.msb == msb && c.lsb == 0; });
            if (mode == MIDI_MODE_GM2)
                search([&](const Candidate &c) { return isMelodic(c) && c.msb == 121 && c.lsb == 0; });
            search([&](const Candidate &c) { return isMelodic(c) && c.msb == 0 && c.lsb == 0; });
            search([&](const Candidate &c) { return isMelodic(c) && c.lsb == lsb; });
        }
        if (isGs || lsb != 64)
        {
            const int highest = std::max(msb, lsb);
            search([&](const Candidate &c) { return isMelodic(c) && (c.msb == highest || c.lsb == highest); });
        }
        search(isMelodic);
    }
    search([](const Candidate &) { return true; });
    return index;
}
