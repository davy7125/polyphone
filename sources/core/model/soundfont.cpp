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

#include "soundfont.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "smpl.h"
#include "instprst.h"
#include "division.h"
#include "treemodel.h"
#include "treeitemfirstlevel.h"
#include "treeitemroot.h"

Soundfont::Soundfont(EltID id) :
    _id(id),
    _smpl(IndexedElementList<Smpl *>()),
    _defaultModulators(new Division(nullptr, this, nullptr, id)),
    _customDefaultModulators(false),
    _velToFilterType(VEL_TO_FILTER_2_04),
    _bankLsbCount(0)
{
    // Prepare the root items and the model
    _rootItem = new TreeItemRoot(EltID(elementUnknown));
    TreeModel * sourceModel = new TreeModel(_rootItem);
    _model = sourceModel;

    _rootItem->attachModel(sourceModel);

    // Built the tree
    _generalTreeItem = new TreeItemFirstLevel(QObject::tr("General"), nullptr, _rootItem, EltID(elementSf2, _id.indexSf2, -1, -1, -1));
    _sampleTreeItem = new TreeItemFirstLevel(QObject::tr("Samples"), (IndexedElementList<TreeItem *> *)&_smpl, _rootItem, EltID(elementRootSmpl, _id.indexSf2, -1, -1, -1));
    _instrumentTreeItem = new TreeItemFirstLevel(QObject::tr("Instruments"), (IndexedElementList<TreeItem *> *)&_inst, _rootItem, EltID(elementRootInst, _id.indexSf2, -1, -1, -1));
    _presetTreeItem = new TreeItemFirstLevel(QObject::tr("Presets"), (IndexedElementList<TreeItem *> *)&_prst, _rootItem, EltID(elementRootPrst, _id.indexSf2, -1, -1, -1));

    _curveLists.push_back(std::unique_ptr<std::vector<SfeCurve>>(new std::vector<SfeCurve>()));

    // Default attributes for a soundfont
    _format = FORMAT_SF2;
    SfVersionTag sfVersionTmp;
    sfVersionTmp.wMajor = 2;
    sfVersionTmp.wMinor = 4;
    _IFIL = sfVersionTmp;
    sfVersionTmp.wMajor = 0;
    sfVersionTmp.wMinor = 0;
    _IVER = sfVersionTmp;
    _ISNG = "EMU8000";
    _INAM = "";
    _IROM = "";
    _ICRD = "";
    _IENG = "";
    _IPRD = "";
    _ICOP = "";
    _ICMT = "";
    _ISFT = "";
    _fileNameForData = "";
    _fileNameInitial = "";
    _numEdition = 0;
    _nameSort = "";
    _extendedLimits = false;
    _isTemporary = false;
}

Soundfont::~Soundfont()
{
    // Possibly delete a temporary file associated to the soundfont
    if (!_fileNameForData.isEmpty() && _fileNameForData != _fileNameInitial)
    {
        // Delete the temporary file
        QFile::remove(_fileNameForData);
    }

    delete _defaultModulators;

    // Delete all presets
    for (int i = _prst.indexCount() - 1; i >= 0; i--)
    {
        InstPrst * elt = _prst.atIndex(i);
        if (elt != nullptr)
        {
            elt->notifyDeletion(false);
            delete elt;
            _prst.takeAtIndex(i);
        }
    }

    // Delete all instruments
    for (int i = _inst.indexCount() - 1; i >= 0; i--)
    {
        InstPrst * elt = _inst.atIndex(i);
        if (elt != nullptr)
        {
            elt->notifyDeletion(false);
            delete elt;
            _inst.takeAtIndex(i);
        }
    }

    // Delete all samples
    for (int i = _smpl.indexCount() - 1; i >= 0; i--)
    {
        Smpl * elt = _smpl.atIndex(i);
        if (elt != nullptr)
        {
            elt->notifyDeletion(false);
            delete _smpl.takeAtIndex(i);
        }
    }

    // Delete headers
    _presetTreeItem->notifyDeletion(false);
    delete _presetTreeItem;
    _instrumentTreeItem->notifyDeletion(false);
    delete _instrumentTreeItem;
    _sampleTreeItem->notifyDeletion(false);
    delete _sampleTreeItem;
    _generalTreeItem->notifyDeletion(false);
    delete _generalTreeItem;

    // Root item
    _model->removeRow(0);
    _rootItem->attachModel(nullptr);
    delete _rootItem;

    // Delete the model
    delete _model;
}

int Soundfont::addSample()
{
    int index = _smpl.add(new Smpl(_smpl.positionCount(), _sampleTreeItem, EltID(elementSmpl, _id.indexSf2, _smpl.indexCount(), -1, -1)));
    _smpl.atIndex(index)->notifyCreated();
    return index;
}

Smpl * Soundfont::getSample(int index)
{
    if (index < _smpl.indexCount())
        return _smpl.atIndex(index);
    return nullptr;
}

bool Soundfont::deleteSample(int index)
{
    // Check that the index is valid
    if (index >= _smpl.indexCount())
        return false;

    Smpl * smpl = _smpl.atIndex(index);
    if (smpl != nullptr)
    {
        // Delete the sample
        smpl->notifyDeletion();
        delete _smpl.takeAtIndex(index);

        // Update the row number of the following samples
        for (int i = index + 1; i < _smpl.indexCount(); i++)
        {
            Smpl * elt = _smpl.atIndex(i);
            if (elt != nullptr)
                elt->decrementRow();
        }

        return true;
    }

    return false;
}

int Soundfont::addInstrument()
{
    int index = _inst.add(new InstPrst(this, _inst.positionCount(), _instrumentTreeItem,
                                       EltID(elementInst, _id.indexSf2, _inst.indexCount(), -1, -1)));
    _inst.atIndex(index)->notifyCreated();
    return index;
}

InstPrst * Soundfont::getInstrument(int index)
{
    if (index < _inst.indexCount())
        return _inst.atIndex(index);
    return nullptr;
}

bool Soundfont::deleteInstrument(int index)
{
    // Check that the index is valid
    if (index >= _inst.indexCount())
        return false;

    InstPrst * inst = _inst.atIndex(index);
    if (inst == nullptr)
        return false;

    // Delete the instrument
    inst->notifyDeletion();
    delete _inst.takeAtIndex(index);

    // Update the row number of the following instruments
    for (int i = index + 1; i < _inst.indexCount(); i++)
    {
        InstPrst * elt = _inst.atIndex(i);
        if (elt != nullptr)
            elt->decrementRow();
    }

    return true;
}

int Soundfont::addPreset()
{
    int index = _prst.add(new InstPrst(this, _prst.positionCount(), _presetTreeItem,
                                       EltID(elementPrst, _id.indexSf2, _prst.indexCount(), -1, -1)));
    _prst.atIndex(index)->notifyCreated();

    // Extra fields for presets
    _prst.atIndex(index)->setExtraField(champ_wPreset, 0);
    _prst.atIndex(index)->setExtraField(champ_wBank, 0);
    _prst.atIndex(index)->setExtraField(champ_dwLibrary, 0);
    _prst.atIndex(index)->setExtraField(champ_dwGenre, 0);
    _prst.atIndex(index)->setExtraField(champ_dwMorphology, 0);

    return index;
}

InstPrst * Soundfont::getPreset(int index)
{
    if (index < _prst.indexCount())
        return _prst.atIndex(index);
    return nullptr;
}

ISynthSample * Soundfont::getSynthSample(int index)
{
    return getSample(index);
}

ISynthInstPrst * Soundfont::getSynthInstrument(int index)
{
    return getInstrument(index);
}

ISynthInstPrst * Soundfont::getSynthPreset(int index)
{
    return getPreset(index);
}

ISynthInstPrst * Soundfont::getInstrumentAt(int position)
{
    return _inst.atPosition(position);
}

ISynthInstPrst * Soundfont::getPresetAt(int position)
{
    return _prst.atPosition(position);
}

bool Soundfont::deletePreset(int index)
{
    // Check that the index is valid
    if (index >= _prst.indexCount())
        return false;

    InstPrst * prst = _prst.atIndex(index);
    if (prst == nullptr)
        return false;

    // Delete the preset
    bool hadBankLsb = prst->hasBankLsb();
    prst->notifyDeletion();
    delete _prst.takeAtIndex(index);

    // Update the row number of the following presets
    for (int i = index + 1; i < _prst.indexCount(); i++)
    {
        InstPrst * elt = _prst.atIndex(i);
        if (elt != nullptr)
            elt->decrementRow();
    }

    if (hadBankLsb)
        bankLsbChanged(false);

    return true;
}

void Soundfont::bankLsbChanged(bool isAdded)
{
    bool wasUsed = isBankLsbUsed();
    _bankLsbCount += (isAdded ? 1 : -1);

    // The text of all presets depends on it
    if (isBankLsbUsed() != wasUsed)
        static_cast<TreeModel *>(_model)->presetsUpdated();
}

QString Soundfont::curvesToString(const std::vector<SfeCurve> &curves)
{
    QJsonArray array;
    for (const SfeCurve &curve : curves)
    {
        QJsonArray points;
        for (const SfeCurve::Point &point : curve.points)
            points << point.x << point.y;
        array << QJsonObject{ { "name", QString::fromStdString(curve.name) }, { "points", points } };
    }
    return curves.empty() ? "" : QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
}

void Soundfont::setCurves(QString text)
{
    std::unique_ptr<std::vector<SfeCurve>> curves(new std::vector<SfeCurve>());
    foreach (QJsonValue value, QJsonDocument::fromJson(text.toUtf8()).array())
    {
        SfeCurve curve;
        curve.name = value.toObject()["name"].toString().toStdString();
        const QJsonArray points = value.toObject()["points"].toArray();
        for (int i = 0; i + 1 < points.count(); i += 2)
            curve.points.push_back({ static_cast<quint16>(points[i].toInt()), static_cast<quint16>(points[i + 1].toInt()) });
        curves->push_back(curve);
    }
    _curveLists.push_back(std::move(curves));
}

QString Soundfont::limitName(QString name) const
{
    if (_format != FORMAT_SFE)
        return name.left(_extendedLimits ? 40 : 20); // The xdta list has 20 more characters

    // 40 bytes in UTF-8, without cutting a character
    while (name.toUtf8().size() > 40)
        name.chop(name.size() > 1 && name.at(name.size() - 1).isLowSurrogate() ? 2 : 1);
    return name;
}

ISynthZone * Soundfont::getDefaultModulators()
{
    return _customDefaultModulators ? _defaultModulators : nullptr;
}
