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

#ifndef DIVISION_H
#define DIVISION_H

#include "basetypes.h"
#include "treeitem.h"
#include "indexedelementlist.h"
#include "isynthsoundfont.h"
#include "sf2reader.h"
class Modulator;
class InstPrst;
class Soundfont;

class Division: public TreeItem, public ISynthZone
{
public:
    Division(InstPrst * instPrst, Soundfont * soundfont, TreeItem * parent, EltID id);
    virtual ~Division() override;

    // Operations on parameters
    bool isSet(AttributeType champ);
    void setGen(AttributeType champ, AttributeValue value);
    void resetGen(AttributeType champ);
    AttributeValue getGen(AttributeType champ);
    bool * getAttributeSet() override { return _attributeSet; }
    AttributeValue * getAttributeValues() override { return _attributeValues; }

    // Generators of an SFe file that are kept but not used
    QString getUnusedGenerators() const { return generatorsToString(_unusedGenerators); }
    void setUnusedGenerators(QString text);
    const std::vector<Sf2Reader::Zone::Generator> &getUnusedGeneratorList() const { return _unusedGenerators; }
    static QString generatorsToString(const std::vector<Sf2Reader::Zone::Generator> &generators);

    // True if the division is not played because of an unknown generator that is required, in it or in the global division
    bool isIgnored();

    void setMute(bool mute);
    bool isMute() override { return _mute; }

    // Operations on modulators
    int addMod();
    Modulator * getMod(int index);
    const IndexedElementList<Modulator *> & getMods() { return _modulators; }
    bool deleteMod(int index);

    // TreeItem implementation
    int childCount() const override;
    TreeItem * child(int row) override;
    QString display() override;
    int row() override;
    int indexOfId(int id) override;

    // ISynthZone implementation (and the attributes above)
    bool isPlayable() override { return !isHidden() && !isMute() && !isIgnored(); }
    int getModulatorCount() override { return _modulators.positionCount(); }
    ModulatorData * getModulatorData(int position) override;

private:
    InstPrst * _instPrst;
    Soundfont * _soundfont;
    IndexedElementList<Modulator *> _modulators;

    AttributeValue * _attributeValues;
    bool * _attributeSet;

    std::vector<Sf2Reader::Zone::Generator> _unusedGenerators;
    bool _hasRequiredGenerator; // Unknown and required
    bool _mute;
};

#endif // DIVISION_H
