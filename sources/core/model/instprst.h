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

#ifndef INSTPRST_H
#define INSTPRST_H

#include "basetypes.h"
#include "treeitem.h"
#include "division.h"
#include "indexedelementlist.h"
class Soundfont;

class InstPrst: public TreeItem, public ISynthInstPrst // Common class for inst and prst
{
public:
    InstPrst(Soundfont * soundfont, int row, TreeItem * parent, EltID id);
    virtual ~InstPrst() override;

    void decrementRow() { _row--; }

    // Division operations
    int addDivision();
    Division * getGlobalDivision() { return _globalDivision; }
    Division * getDivision(int index);
    const IndexedElementList<Division *> & getDivisions() { return _divisions; }
    bool deleteDivision(int index);
    int indexOfId(int id) override;

    void setAlwaysPlay(bool alwaysPlay);
    bool isAlwaysPlayed() override { return _alwaysPlay; }

    // Name, extra fields
    void setName(QString name);
    QString getName() { return _name; }
    void setExtraField(AttributeType champ, int value);
    void setHidden(bool isHidden) override;
    bool hasBankLsb() { return !_isHidden && getExtraField(champ_wBank) > 0xFF; }
    int getExtraField(AttributeType champ);

    // TreeItem implementation
    int childCount() const override;
    TreeItem * child(int row) override;
    QString display() override;
    QString sortText() override;
    int row() override { return _row; }

    // ISynthInstPrst implementation (and isAlwaysPlayed above)
    int getIndex() override { return _id.indexElt; }
    bool isPlayable() override { return !isHidden(); }
    int getPresetNumber() override { return getExtraField(champ_wPreset); }
    int getBankNumber() override { return getExtraField(champ_wBank); }
    ISynthZone * getGlobalZone() override { return _globalDivision; }
    int getZoneCount() override { return _divisions.positionCount(); }
    ISynthZone * getZone(int position) override { return _divisions.atPosition(position); }

private:
    Soundfont * _soundfont;
    IndexedElementList<Division *> _divisions;
    Division * _globalDivision;
    int _row;
    QString _name;
    QString _nameSort;
    int _extraFields[5]; // Used for presets only

    bool _alwaysPlay;
};

#endif // INSTPRST_H
