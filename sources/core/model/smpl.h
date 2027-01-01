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

#ifndef SMPL_H
#define SMPL_H

#include "basetypes.h"
#include "sound.h"
#include "treeitem.h"
#include "isynthsoundfont.h"
class Soundfont;

class Smpl: public TreeItem, public ISynthSample
{
public:
    Smpl(int row, TreeItem * parent, EltID id);
    virtual ~Smpl() override {}
    void decrementRow() { _row--; }

    void setName(QString name);
    QString getName() { return _name; }

    Sound _sound;
    quint32 _dwSampleLink;
    SFSampleLink _sfSampleType;

    // TreeItem implementation
    int childCount() const override;
    TreeItem * child(int row) override;
    QString display() override;
    QString sortText() override;
    int row() override { return _row; }
    int indexOfId(int id) override;

    // ISynthSample implementation
    bool loadData() override { _sound.loadSample(); return true; }
    void getData(quint32 &length, qint16 * &data16, quint8 * &data24, bool getCopy) override {
        if (_sound.isSilent())
        {
            length = 0;
            data16 = nullptr;
            data24 = nullptr;
        }
        else
            _sound.getData(length, data16, data24, false, getCopy);
    }
    float getScale() override { return _sound.getScale(); }
    float getPeak() override { return _sound.getPeak(); }
    quint32 getSampleRate() override { return _sound.getUInt32(champ_dwSampleRate); }
    quint32 getLength() override { return _sound.getUInt32(champ_dwLength); }
    quint32 getLoopStart() override { return _sound.getUInt32(champ_dwStartLoop); }
    quint32 getLoopEnd() override { return _sound.getUInt32(champ_dwEndLoop); }
    quint32 getRootKey() override { return _sound.getUInt32(champ_byOriginalPitch); }
    qint32 getPitchCorrection() override { return _sound.getInt32(champ_chPitchCorrection); }
    SFSampleLink getSampleType() override { return _sfSampleType; }
    int getLinkedSampleIndex() override { return static_cast<int>(_dwSampleLink); }

private:
    int _row;
    QString _name;
    QString _nameSort;
};

#endif // SMPL_H
