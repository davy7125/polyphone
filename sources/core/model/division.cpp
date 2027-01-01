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

#include "division.h"
#include "modulator.h"
#include "instprst.h"
#include "soundfont.h"
#include "smpl.h"
#include "sferules.h"
#include <QDebug>

Division::Division(InstPrst * instPrst, Soundfont * soundfont, TreeItem * parent, EltID id) : TreeItem(id, parent),
    _instPrst(instPrst),
    _soundfont(soundfont),
    _hasRequiredGenerator(false),
    _mute(false)
{
    _attributeValues = new AttributeValue[GENERATOR_COUNT];
    memset((void *)_attributeValues, 0, GENERATOR_COUNT * sizeof(AttributeValue));
    _attributeSet = new bool[GENERATOR_COUNT];
    memset((void *)_attributeSet, 0, GENERATOR_COUNT * sizeof(bool));
}

Division::~Division()
{
    for (int i = _modulators.indexCount() - 1; i >= 0; i--)
    {
        Modulator * elt = _modulators.atIndex(i);
        if (elt != nullptr)
            delete _modulators.takeAtIndex(i);
    }

    delete [] _attributeValues;
    delete [] _attributeSet;
}

bool Division::isSet(AttributeType champ)
{
    return champ < GENERATOR_COUNT && _attributeSet[champ];
}

AttributeValue Division::getGen(AttributeType champ)
{
    bool returnDefault = false;
    if (champ >= GENERATOR_COUNT)
    {
        qWarning() << "Attempt to read field" << champ << "of a division";
        returnDefault = true;
    }
    else if (!_attributeSet[champ])
        returnDefault = true;

    if (returnDefault)
    {
        AttributeValue value;
        value.wValue = 0;
        return value;
    }

    return _attributeValues[champ];
}

void Division::setGen(AttributeType champ, AttributeValue value)
{
    if (champ >= GENERATOR_COUNT)
    {
        qWarning() << "Attempt to write field" << champ << "of a division";
        return;
    }

    if (value.shValue == -1 && (champ == champ_overridingRootKey || champ == champ_keynum || champ == champ_velocity))
    {
        // Reset the parameter instead
        resetGen(champ);
        return;
    }

    _attributeSet[champ] = true;
    _attributeValues[champ] = value;
    if (champ == champ_sampleID || champ == champ_instrument || champ == champ_keyRange)
        notifyUpdate();
}

void Division::resetGen(AttributeType champ)
{
    if (champ >= GENERATOR_COUNT)
    {
        qWarning() << "Attempt to reset field" << champ << "of a division";
        return;
    }

    _attributeSet[champ] = false;
    if (champ == champ_keyRange)
        notifyUpdate();
}

QString Division::generatorsToString(const std::vector<Sf2Reader::Zone::Generator> &generators)
{
    // "number:value" separated by spaces
    QStringList list;
    for (const Sf2Reader::Zone::Generator &generator : generators)
        list << QString("%1:%2").arg(generator.oper).arg(generator.amount);
    return list.join(" ");
}

void Division::setUnusedGenerators(QString text)
{
    _unusedGenerators.clear();
    _hasRequiredGenerator = false;
    foreach (QString element, text.split(" "))
    {
        const QStringList values = element.split(":");
        if (values.count() != 2)
            continue;
        const quint16 oper = values[0].toUShort();
        _unusedGenerators.push_back({ oper, values[1].toUShort() });
        if ((oper & SfeRules::FLAG_REQUIRED) && !SfeRules::isGenerator(oper & 0x7FFF))
            _hasRequiredGenerator = true;
    }
}

bool Division::isIgnored()
{
    if (_hasRequiredGenerator)
        return true;
    Division * globalDivision = _instPrst == nullptr ? nullptr : _instPrst->getGlobalDivision();
    return globalDivision != nullptr && globalDivision->_hasRequiredGenerator;
}

int Division::addMod()
{
    return _modulators.add(new Modulator(_modulators.indexCount()));
}

Modulator * Division::getMod(int index)
{
    if (index < _modulators.indexCount())
        return _modulators.atIndex(index);
    return nullptr;
}

bool Division::deleteMod(int index)
{
    if (index >= _modulators.indexCount())
        return false;

    delete _modulators.takeAtIndex(index);
    return true;
}

int Division::childCount() const
{
    return 0;
}

TreeItem * Division::child(int row)
{
    Q_UNUSED(row)
    return nullptr;
}

QString Division::display()
{
    QString display = "";

    // Take the name of the corresponding element
    ElementType type = this->getId().typeElement;
    if (type == elementInstSmpl && isSet(champ_sampleID))
    {
        Smpl * smpl = _soundfont->getSample(getGen(champ_sampleID).dwValue);
        if (smpl != nullptr)
            display = smpl->display();
    }
    else if (type == elementPrstInst && isSet(champ_instrument))
    {
        InstPrst * inst = _soundfont->getInstrument(getGen(champ_instrument).dwValue);
        if (inst != nullptr)
            display = inst->display();
    }

    return display.isEmpty() ? "..." : display;
}

int Division::row()
{
    // Shouldn't be used (parent->row() will never point on a division)
    return _instPrst->indexOfId(_id.indexElt);
}

int Division::indexOfId(int id)
{
    Q_UNUSED(id)
    return -1;
}

void Division::setMute(bool mute)
{
    _mute = mute;
    notifyUpdate();
}

ModulatorData * Division::getModulatorData(int position)
{
    Modulator * modulator = _modulators.atPosition(position);
    return modulator->isHidden() ? nullptr : &modulator->_data;
}
