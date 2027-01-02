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

#include "soundfontmanager.h"
#include "sfeconversion.h"
#include "soundfontbuilder.h"
#include "actionmanager.h"
#include "soundfonts.h"
#include "soundfont.h"
#include "smpl.h"
#include "instprst.h"
#include "division.h"
#include "modulator.h"
#include "action.h"
#include "indexedelementlist.h"
#include "utils.h"
#include "solomanager.h"
#include "coresettings.h"

SoundfontManager * SoundfontManager::s_instance = nullptr;

SoundfontManager * SoundfontManager::getInstance()
{
    if (s_instance == nullptr)
        s_instance = new SoundfontManager();
    return s_instance;
}

void SoundfontManager::kill()
{
    if (s_instance != nullptr)
    {
        delete s_instance;
        s_instance = nullptr;
    }
}

QAbstractItemModel * SoundfontManager::getModel(int indexSf2)
{
    return _soundfonts->getModel(indexSf2);
}

SoundfontManager::SoundfontManager() :
    _soundfonts(new Soundfonts()),
    _undoRedo(new ActionManager()),
    _solo(new SoloManager(this)),
    _parameterForCustomizingKeyboardChanged(false)
{
    connect(_undoRedo, SIGNAL(dropId(EltID)), this, SLOT(onDropId(EltID)));
}

SoundfontManager::~SoundfontManager()
{
    delete _solo;
    delete _undoRedo;
    delete _soundfonts;
}

// Ajout / suppression des données
void SoundfontManager::remove(EltID id, int *message)
{
    QMutexLocker locker(&_mutex);
    this->remove(id, false, true, message);
}

void SoundfontManager::onDropId(EltID id)
{
    QMutexLocker locker(&_mutex);
    this->remove(id, true, false);
}

// Accès / modification des propriétés
bool SoundfontManager::isSet(EltID id, AttributeType champ)
{
    QMutexLocker locker(&_mutex);
    bool value = false;
    if (!this->isValid(id))
        return value;

    // Type d'élément à analyser
    switch (id.typeElement)
    {
    case elementSf2:
        // Analyse d'un sf2
        value = true;
        break;
    case elementSmpl:
        // Analyse d'un sample
        value = true;
        break;
    case elementInst:
        // Analyse d'un instrument
        value = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->isSet(champ);
        break;
    case elementPrst:
        // Analyse d'un preset
        switch (champ)
        {
        case champ_wPreset:
        case champ_wBank:
        case champ_dwLibrary:
        case champ_dwGenre:
        case champ_dwMorphology:
            value = true;
            break;
        default:
            value = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->isSet(champ);
        }
        break;
    case elementInstSmpl:{
        // Analyse d'un sample lié à un instrument
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        value = tmp->isSet(champ);
    }break;
    case elementPrstInst:{
        // Analyse d'un instrument lié à un preset
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        value = tmp->isSet(champ);
    }break;
    case elementInstMod:
        // Analyse d'un mod d'un instrument
        value = true;
        break;
    case elementPrstMod:
        // Analyse d'un mod d'un preset
        value = true;
        break;
    case elementInstSmplMod:
        // Analyse d'un mod d'un sample lié à un instrument
        value = true;
        break;
    case elementPrstInstMod:
        // Analyse d'un mod d'un instrument lié à un preset
        value = true;
        break;
    case elementSf2Mod:
        value = true;
        break;
    default:
        break;
    }
    return value;
}

AttributeValue SoundfontManager::get(EltID id, AttributeType champ)
{
    QMutexLocker locker(&_mutex);
    AttributeValue value;
    value.dwValue = 0;
    if (!this->isValid(id))
        return value;

    // Type d'élément à analyser
    switch (id.typeElement)
    {
    case elementSf2:{
        // Analyse d'un SF2
        Soundfont *tmp = _soundfonts->getSoundfont(id.indexSf2);
        switch (champ)
        {
        case champ_format:
            value.wValue = static_cast<quint16>(tmp->_format);
            break;
        case champ_IFIL:
            value.sfVerValue = tmp->_IFIL;
            break;
        case champ_IVER:
            value.sfVerValue = tmp->_IVER;
            break;
        case champ_wBpsInit:
            value.wValue = tmp->_wBpsInit;
            break;
        case champ_wBpsSave:
            value.wValue = tmp->_wBpsSave;
            break;
        case champ_customDefaultMods:
            value.wValue = tmp->hasCustomDefaultModulators() ? 1 : 0;
            break;
        case champ_extendedLimits:
            value.wValue = tmp->_extendedLimits ? 1 : 0;
            break;
        default:
            break;
        }
    }break;
    case elementSmpl:{
        // Analyse d'un sample
        Smpl *tmp = _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt);
        switch (champ)
        {
        case champ_dwLength:
            value.dwValue = tmp->_sound.getUInt32(champ_dwLength); break;
        case champ_dwStartLoop:
            value.dwValue = tmp->_sound.getUInt32(champ_dwStartLoop); break;
        case champ_dwEndLoop:
            value.dwValue = tmp->_sound.getUInt32(champ_dwEndLoop); break;
        case champ_dwSampleRate:
            value.dwValue = tmp->_sound.getUInt32(champ_dwSampleRate); break;
        case champ_bpsFile:
            value.wValue = tmp->_sound.getUInt32(champ_bpsFile); break;
        case champ_wChannel:
            value.wValue = tmp->_sound.getUInt32(champ_wChannel); break;
        case champ_wChannels:
            value.wValue = tmp->_sound.getUInt32(champ_wChannels); break;
        case champ_byOriginalPitch:
            value.bValue = tmp->_sound.getUInt32(champ_byOriginalPitch); break;
        case champ_chPitchCorrection:
            value.cValue = tmp->_sound.getInt32(champ_chPitchCorrection); break;
        case champ_wSampleLink:
            value.dwValue = tmp->_dwSampleLink; break;
        case champ_sfSampleType:
            value.sfLinkValue = tmp->_sfSampleType; break;
        default:
            break;
        }
    }break;
    case elementInst:{
        // Analyse d'un instrument
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        switch (champ)
        {
        case champ_mute:
            value.dwValue = 0;
            break;
        case champ_alwaysPlayed:
            value.bValue = tmp->isAlwaysPlayed() ? 1 : 0;
            break;
        default:
            value = tmp->getGlobalDivision()->getGen(champ);
            break;
        }
    }break;
    case elementPrst:{
        // Analyse d'un preset
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        switch (champ)
        {
        case champ_wPreset: case champ_wBank:
            value.wValue = tmp->getExtraField(champ);
            break;
        case champ_dwLibrary: case champ_dwGenre: case champ_dwMorphology:
            value.dwValue = tmp->getExtraField(champ);
            break;
        case champ_mute:
            value.dwValue = 0;
            break;
        case champ_alwaysPlayed:
            value.bValue = tmp->isAlwaysPlayed() ? 1 : 0;
            break;
        default:
            value = tmp->getGlobalDivision()->getGen(champ);
            break;
        }
    }break;
    case elementInstSmpl:{
        // Analyse d'un sample lié à un instrument
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        switch (champ)
        {
        case champ_mute:
            value.bValue = (tmp->isMute() ? 1 : 0);
            break;
        case champ_alwaysPlayed:
            value.dwValue = 0;
            break;
        default:
            value = tmp->getGen(champ);
            break;
        }
    }break;
    case elementPrstInst:{
        // Analyse d'un instrument lié à un preset
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        switch (champ)
        {
        case champ_mute:
            value.bValue = (tmp->isMute() ? 1 : 0);
            break;
        case champ_alwaysPlayed:
            value.dwValue = 0;
            break;
        default:
            value = tmp->getGen(champ);
            break;
        }
    }break;
    case elementInstMod: case elementPrstMod: case elementInstSmplMod: case elementPrstInstMod: case elementSf2Mod:{
        // Analyse d'un mod
        Modulator *tmp = nullptr;
        switch (id.typeElement)
        {
        case elementSf2Mod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision()->getMod(id.indexMod);
            break;
        case elementInstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->getMod(id.indexMod);
            break;
        case elementPrstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->getMod(id.indexMod);
            break;
        case elementInstSmplMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod);
            break;
        case elementPrstInstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod);
            break;
        default:
            break;
        }
        switch (champ)
        {
        case champ_sfModSrcOper:
            value.sfModValue = tmp->_data.srcOper; break;
        case champ_sfModDestOper:
            value.wValue = tmp->_data.destOper; break;
        case champ_modAmount:
            value.shValue = tmp->_data.amount; break;
        case champ_sfModAmtSrcOper:
            value.sfModValue = tmp->_data.amtSrcOper; break;
        case champ_sfModTransOper:
            value.sfTransValue = tmp->_data.transOper; break;
        case champ_indexMod:
            value.wValue = tmp->_data.index; break;
        case champ_modExtended:
            value.dwValue = tmp->_data.extension.isSet ? 1 : 0; break;
        case champ_modSrcCurve:
            value.dwValue = tmp->_data.extension.srcCurve; break;
        case champ_modAmtSrcCurve:
            value.dwValue = tmp->_data.extension.amtSrcCurve; break;
        case champ_modReserved1:
            value.dwValue = tmp->_data.extension.reserved[0]; break;
        case champ_modReserved2:
            value.dwValue = tmp->_data.extension.reserved[1]; break;
        default:
            break;
        }
    }break;
    case elementInstGen: case elementPrstGen: case elementInstSmplGen: case elementPrstInstGen:{
        // Analyse d'un gen
        Division * division = nullptr;
        switch (id.typeElement)
        {
        case elementInstGen:
            division = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision();
            break;
        case elementPrstGen:
            division = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision();
            break;
        case elementInstSmplGen:
            division = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
            break;
        case elementPrstInstGen:
            division = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
            break;
        default:
            break;
        }
        value = division->getGen(champ);
    }break;
    default:
        break;
    }

    return value;
}

Sound * SoundfontManager::getSound(EltID id)
{
    QMutexLocker locker(&_mutex);
    Sound * sound = nullptr;
    if (!this->isValid(id))
        return sound;

    if (id.typeElement == elementSmpl)
        sound = &_soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt)->_sound;

    return sound;
}

QString SoundfontManager::getQstr(EltID id, AttributeType champ)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(id))
        return "";

    // Type d'élément à analyser
    QString ret = "";
    switch (id.typeElement)
    {
    case elementSf2:{
        // Analyse d'un SF2
        Soundfont *tmp = _soundfonts->getSoundfont(id.indexSf2);
        switch (champ)
        {
        case champ_name:
            ret = tmp->_INAM; break;
        case champ_nameSort:
            ret = tmp->_nameSort; break;
        case champ_ISNG:
            ret = tmp->_ISNG; break;
        case champ_IROM:
            ret = tmp->_IROM; break;
        case champ_ICRD:
            ret = tmp->_ICRD; break;
        case champ_IENG:
            ret = tmp->_IENG; break;
        case champ_IPRD:
            ret = tmp->_IPRD; break;
        case champ_ICOP:
            ret = tmp->_ICOP; break;
        case champ_ICMT:
            ret = tmp->_ICMT; break;
        case champ_ISFT:
            ret = tmp->_ISFT; break;
        case champ_filenameInitial:
            ret = tmp->_fileNameInitial; break;
        case champ_filenameForData:
            ret = tmp->_fileNameForData; break;
        case champ_curves:
            ret = Soundfont::curvesToString(tmp->getCurves()); break;
        default:
            break;
        }
    }break;
    case elementSmpl:{
        // Analyse d'un sample
        Smpl *tmp = _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt);
        switch (champ)
        {
        case champ_name:
            ret = tmp->getName(); break;
        case champ_nameSort:
            ret = tmp->sortText(); break;
        case champ_filenameForData:
            ret = tmp->_sound.getFileName(); break;
        default:
            break;
        }
    }break;
    case elementInst:{
        // Analyse d'un instrument
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        switch (champ)
        {
        case champ_name:
            ret = tmp->getName(); break;
        case champ_nameSort:
            ret = tmp->sortText(); break;
        default:
            break;
        }
    }break;
    case elementPrst:{
        // Analyse d'un preset
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        switch (champ)
        {
        case champ_name:
            ret = tmp->getName(); break;
        case champ_nameSort:
            ret = tmp->sortText(); break;
        default:
            break;
        }
    }break;
    default:
        break;
    }

    if (champ == champ_unusedGenerators)
    {
        Division * division = getDivision(id);
        if (division != nullptr)
            ret = division->getUnusedGenerators();
    }

    return ret;
}

Division * SoundfontManager::getDivision(EltID id)
{
    Soundfont * soundfont = _soundfonts->getSoundfont(id.indexSf2);
    if (soundfont == nullptr)
        return nullptr;
    const bool isInst = (id.typeElement == elementInst || id.typeElement == elementInstSmpl);
    if (!isInst && id.typeElement != elementPrst && id.typeElement != elementPrstInst)
        return nullptr;
    InstPrst * instPrst = isInst ? soundfont->getInstrument(id.indexElt) : soundfont->getPreset(id.indexElt);
    if (instPrst == nullptr)
        return nullptr;
    return (id.typeElement == elementInst || id.typeElement == elementPrst) ? instPrst->getGlobalDivision() :
                                                                              instPrst->getDivision(id.indexElt2);
}

// Attributes of the actions having a text
static bool isText(AttributeType champ)
{
    return (champ >= champ_filenameInitial && champ <= champ_nameSort) || champ == champ_unusedGenerators || champ == champ_curves;
}

QVector<float> SoundfontManager::getDataFloat(EltID idSmpl)
{
    QMutexLocker locker(&_mutex);
    QVector<float> baRet;
    if (!this->isValid(idSmpl))
        return baRet;

    Smpl *tmp = _soundfonts->getSoundfont(idSmpl.indexSf2)->getSample(idSmpl.indexElt);
    return tmp->_sound.getDataFloat(false);
}

QList<int> SoundfontManager::getSiblings(EltID &id)
{
    QMutexLocker locker(&_mutex);

    if (!this->isValid(id, true, true))
        return QList<int>();

    QList<int> result;
    switch (id.typeElement)
    {
    case elementSf2:
        result = _soundfonts->getSoundfontIds();
        break;
    case elementSmpl: {
        QVectorIterator<Smpl*> i(_soundfonts->getSoundfont(id.indexSf2)->getSamples().values());
        while (i.hasNext())
        {
            Smpl * elt = i.next();
            if (!elt->isHidden())
                result << elt->getId().indexElt;
        }
    } break;
    case elementInst: {
        QVectorIterator<InstPrst*> i(_soundfonts->getSoundfont(id.indexSf2)->getInstruments().values());
        while (i.hasNext())
        {
            InstPrst* elt = i.next();
            if (!elt->isHidden())
                result << elt->getId().indexElt;
        }
    } break;
    case elementPrst: {
        QVectorIterator<InstPrst*> i(_soundfonts->getSoundfont(id.indexSf2)->getPresets().values());
        while (i.hasNext())
        {
            InstPrst* elt = i.next();
            if (!elt->isHidden())
                result << elt->getId().indexElt;
        }
    } break;
    case elementInstSmpl: {
        QVectorIterator<Division*> i(_soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivisions().values());
        while (i.hasNext())
        {
            Division* elt = i.next();
            if (!elt->isHidden())
                result << elt->getId().indexElt2;
        }
    } break;
    case elementPrstInst: {
        QVectorIterator<Division*> i(_soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivisions().values());
        while (i.hasNext())
        {
            Division* elt = i.next();
            if (!elt->isHidden())
                result << elt->getId().indexElt2;
        }
    } break;
    case elementInstMod: {
        QVectorIterator<Modulator*> i(_soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->getMods().values());
        while (i.hasNext())
        {
            Modulator* elt = i.next();
            if (!elt->isHidden())
                result << elt->_id;
        }
    } break;
    case elementPrstMod: {
        QVectorIterator<Modulator*> i(_soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->getMods().values());
        while (i.hasNext())
        {
            Modulator* elt = i.next();
            if (!elt->isHidden())
                result << elt->_id;
        }
    } break;
    case elementInstSmplMod: {
        QVectorIterator<Modulator*> i(_soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->getMods().values());
        while (i.hasNext())
        {
            Modulator* elt = i.next();
            if (!elt->isHidden())
                result << elt->_id;
        }
    } break;
    case elementPrstInstMod: {
        QVectorIterator<Modulator*> i(_soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->getMods().values());
        while (i.hasNext())
        {
            Modulator* elt = i.next();
            if (!elt->isHidden())
                result << elt->_id;
        }
    } break;
    case elementSf2Mod: {
        QVectorIterator<Modulator*> i(_soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision()->getMods().values());
        while (i.hasNext())
        {
            Modulator* elt = i.next();
            if (!elt->isHidden())
                result << elt->_id;
        }
    } break;
    case elementInstGen: {
        Division * div = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision();
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                result << i;
    } break;
    case elementPrstGen: {
        Division * div = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision();
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                result << i;
    } break;
    case elementInstSmplGen: {
        Division * div = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                result << i;
    } break;
    case elementPrstInstGen: {
        Division * div = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                result << i;
    } break;
    default:
        break;
    }

    return result;
}

/// ACTION MANAGER ///

void SoundfontManager::endEditing(QString editingSource)
{
    QMutexLocker locker(&_mutex);

    // Close the action set and get the list of sf2 that have been edited
    QList<int> sf2Indexes = _undoRedo->commitActionSet();
    if (!sf2Indexes.empty())
        emit editingDone(editingSource, sf2Indexes);

    // Possibly notify that the keyboard needs to be updated
    if (_parameterForCustomizingKeyboardChanged)
    {
        emit parameterForCustomizingKeyboardChanged();
        _parameterForCustomizingKeyboardChanged = false;
    }
}

void SoundfontManager::clearNewEditing()
{
    QMutexLocker locker(&_mutex);
    _undoRedo->clearCurrentActionSet();
    _parameterForCustomizingKeyboardChanged = false;
}

void SoundfontManager::revertNewEditing()
{
    QMutexLocker locker(&_mutex);
    undo(_undoRedo->getCurrentActions());
    _undoRedo->clearCurrentActionSet();
    _parameterForCustomizingKeyboardChanged = false;
}

bool SoundfontManager::isUndoable(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    return _undoRedo->isUndoable(indexSf2);
}

bool SoundfontManager::isRedoable(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    return _undoRedo->isRedoable(indexSf2);
}

void SoundfontManager::undo(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    QList<int> sf2Indexes = undo(_undoRedo->undo(indexSf2));
    if (!sf2Indexes.empty())
        emit editingDone("command:undo", sf2Indexes);
}

QList<int> SoundfontManager::undo(QList<Action *> actions)
{
    // Process actions in order
    QList<int> sf2Indexes;
    foreach (Action * action, actions)
    {
        if (!sf2Indexes.contains(action->id.indexSf2))
            sf2Indexes << action->id.indexSf2;
        switch (action->typeAction)
        {
        case Action::TypeCreation: {
            // Hide the element
            int message = 1;
            this->remove(action->id, false, false, &message);
        }break;
        case Action::TypeRemoval:
            // Display the element
            this->display(action->id);
            break;
        case Action::TypeUpdate:
        case Action::TypeChangeToDefault:
            // Back to the old value
            if (isText(action->champ))
                this->set(action->id, action->champ, action->qOldValue); // QString
            else if (action->champ == champ_sampleData)
            {
                // Reinterpret data (QVector<float>)
                int size = action->bOldValue.size() / sizeof(float);
                const float* ptr = reinterpret_cast<const float*>(action->bOldValue.constData());
                QVector<float> fOldValue = QVector<float>(ptr, ptr + size);
                this->setData(action->id, fOldValue);
            }
            else if (action->champ == champ_sampleRawData)
                this->setRawData(action->id, action->bOldValue, action->qOldValue.toLongLong());
            else
                this->set(action->id, action->champ, action->vOldValue); // Valeur
            break;
        case Action::TypeChangeFromDefault:
            // Return to the old value, reset
            this->reset(action->id, action->champ);
            break;
        default:
            break;
        }
    }
    _undoRedo->clearCurrentActionSet();

    return sf2Indexes;
}

void SoundfontManager::redo(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    QList<Action *> actions = _undoRedo->redo(indexSf2);

    // Process actions in reverse order
    Action * action;
    QList<int> sf2Indexes;
    for (int i = actions.count() - 1; i >= 0; i--)
    {
        action = actions[i];
        if (!sf2Indexes.contains(action->id.indexSf2))
            sf2Indexes << action->id.indexSf2;
        switch (action->typeAction)
        {
        case Action::TypeCreation:
            // Display element
            this->display(action->id);
            break;
        case Action::TypeRemoval:{
            // Hide elemnet
            int message = 1;
            this->remove(action->id, false, false, &message);
        }break;
        case Action::TypeUpdate:
        case Action::TypeChangeFromDefault:
            // Apply again the new value
            if (isText(action->champ))
                this->set(action->id, action->champ, action->qNewValue); // QString
            else if (action->champ == champ_sampleData)
            {
                // Reinterpret data (QVector<float>)
                int size = action->bNewValue.size() / sizeof(float);
                const float* ptr = reinterpret_cast<const float*>(action->bNewValue.constData());
                QVector<float> fNewValue = QVector<float>(ptr, ptr + size);
                this->setData(action->id, fNewValue);
            }
            else if (action->champ == champ_sampleRawData)
                this->setRawData(action->id, action->bNewValue, action->qNewValue.toLongLong());
            else
                this->set(action->id, action->champ, action->vNewValue); // Valeur
            break;
        case Action::TypeChangeToDefault:
            // Apply the new value, reset
            this->reset(action->id, action->champ);
            break;
        default:
            break;
        }
    }
    _undoRedo->clearCurrentActionSet();

    if (!sf2Indexes.empty())
        emit editingDone("command:redo", sf2Indexes);
}

void SoundfontManager::markAsSaved(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    _soundfonts->getSoundfont(indexSf2)->_numEdition = this->_undoRedo->getEdition(indexSf2);
    emit editingDone("command:save", QList<int>() << indexSf2);
}

bool SoundfontManager::isEdited(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    if (_soundfonts->getSoundfont(indexSf2) == nullptr)
        return false;
    return this->_undoRedo->getEdition(indexSf2) != _soundfonts->getSoundfont(indexSf2)->_numEdition;
}

void SoundfontManager::setTemporary(int indexSf2, bool isTemporary)
{
    QMutexLocker locker(&_mutex);
    if (_soundfonts->getSoundfont(indexSf2) != nullptr)
        _soundfonts->getSoundfont(indexSf2)->_isTemporary = isTemporary;
}

bool SoundfontManager::isTemporary(int indexSf2)
{
    QMutexLocker locker(&_mutex);
    if (_soundfonts->getSoundfont(indexSf2) == nullptr)
        return false;
    return _soundfonts->getSoundfont(indexSf2)->_isTemporary;
}

// Add a child to ID
int SoundfontManager::add(EltID id)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(id, false, true))
        return -1;

    int i = -1;

    switch (id.typeElement)
    {
    case elementSf2: {
        // Create a new SF2
        i = id.indexSf2 = _soundfonts->addSoundfont();

        // Initialisation bps
        AttributeValue valTmp;
        valTmp.wValue = 16;
        this->set(id, champ_wBpsInit, valTmp);
        this->set(id, champ_wBpsSave, valTmp);
    } break;
    case elementSmpl:
        // Create a new sample
        i = id.indexElt = _soundfonts->getSoundfont(id.indexSf2)->addSample();
        break;
    case elementInst:
        // Create a new instrument
        i = id.indexElt = _soundfonts->getSoundfont(id.indexSf2)->addInstrument();
        break;
    case elementPrst:
        // Create a new preset
        i = id.indexElt = _soundfonts->getSoundfont(id.indexSf2)->addPreset();
        break;
    case elementInstSmpl:
        // Add a new sample in an instrument
        i = id.indexElt2 = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->addDivision();
        break;
    case elementPrstInst:
        // Add a new instrument in a preset
        i = id.indexElt2 = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->addDivision();
        break;
    case elementInstMod: case elementPrstMod: case elementInstSmplMod: case elementPrstInstMod: case elementSf2Mod:{
        // Add a new mod
        Division *bag = nullptr;
        switch (id.typeElement)
        {
        case elementSf2Mod:
            // Default modulator of a soundfont
            bag = _soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision();
            break;
        case elementInstMod:
            // For an instrument
            bag = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision();
            break;
        case elementPrstMod:
            // For a preset
            bag = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision();
            break;
        case elementInstSmplMod:
            // For a sample linked to an instrument
            bag = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
            break;
        case elementPrstInstMod:
            // For an instrument linked to a preset
            bag = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
            break;
        default:
            break;
        }
        i = id.indexMod = bag->addMod();

        // Fill the index
        AttributeValue val;
        val.wValue = id.indexMod;
        this->set(id, champ_indexMod, val);
    }break;
    default:
        break;
    }

    // Create and store an action
    Action *action = new Action();
    action->typeAction = Action::TypeCreation;
    action->id = id;
    this->_undoRedo->add(action);

    return i;
}

int SoundfontManager::remove(EltID id, bool permanently, bool storeAction, int *message)
{
    if (!this->isValid(id, permanently)) // Hidden ID are accepted for a permanent removal
        return 1;

    switch (id.typeElement)
    {
    case elementSf2:{
        permanently = true; // No undo possible after a file is closed
        storeAction = false;

        // Delete presets
        QVector<InstPrst *> presets = _soundfonts->getSoundfont(id.indexSf2)->getPresets().values();
        for (int i = presets.count() - 1; i >= 0; i--)
            this->remove(presets[i]->getId(), true, storeAction, message);

        // Delete instruments
        QVector<InstPrst *> instruments = _soundfonts->getSoundfont(id.indexSf2)->getInstruments().values();
        for (int i = instruments.count() - 1; i >= 0; i--)
            this->remove(instruments[i]->getId(), true, storeAction, message);

        // Delete samples
        QVector<Smpl *> samples = _soundfonts->getSoundfont(id.indexSf2)->getSamples().values();
        for (int i = samples.count() - 1; i >= 0; i--)
            this->remove(samples[i]->getId(), true, storeAction, message);

        // Finally delete sf2
        _soundfonts->deleteSoundfont(id.indexSf2);
        _undoRedo->dropSoundfont(id.indexSf2);
        emit soundfontClosed(id.indexSf2);
    }break;
    case elementSmpl:{
        // Check that no instruments use the sample
        QVector<InstPrst *> instruments = _soundfonts->getSoundfont(id.indexSf2)->getInstruments().values();
        foreach (InstPrst * instTmp, instruments)
        {
            if (!instTmp->isHidden())
            {
                foreach (Division *bagTmp, instTmp->getDivisions().values())
                {
                    if (!bagTmp->isHidden() && bagTmp->isSet(champ_sampleID) &&
                            bagTmp->getGen(champ_sampleID).dwValue == id.indexElt)
                    {
                        if (message != nullptr && (*message) % 2 != 0)
                            *message *= 2;
                        return 1;
                    }
                }
            }
        }

        // Linked sample?
        EltID id2(elementSmpl, id.indexSf2, 0, 0, 0);
        AttributeValue value;
        foreach (Smpl * smplTmp, _soundfonts->getSoundfont(id.indexSf2)->getSamples().values())
        {
            if (!smplTmp->isHidden() && smplTmp->_dwSampleLink == id.indexElt)
            {
                id2 = smplTmp->getId();
                value.dwValue = 0;
                this->set(id2, champ_wSampleLink, value);
                value.sfLinkValue = monoSample;
                this->set(id2, champ_sfSampleType, value);
            }
        }

        // Delete or hide the sample?
        if (permanently)
            _soundfonts->getSoundfont(id.indexSf2)->deleteSample(id.indexElt);
        else
            _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt)->setHidden(true);
    }break;
    case elementInst:{
        // Check that no presets use the instrument
        QVector<InstPrst *> presets = _soundfonts->getSoundfont(id.indexSf2)->getPresets().values();
        foreach (InstPrst * prstTmp, presets)
        {
            if (!prstTmp->isHidden())
            {
                foreach (Division *bagTmp, prstTmp->getDivisions().values())
                {
                    if (!bagTmp->isHidden() && bagTmp->isSet(champ_instrument) &&
                            bagTmp->getGen(champ_instrument).dwValue == id.indexElt)
                    {
                        if (message != nullptr && (*message) % 3 != 0)
                            *message *= 3;
                        return 1;
                    }
                }
            }
        }

        // Propagation aux samples liés
        QVector<Division*> divisions = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivisions().values();
        for (int i = divisions.count() - 1; i >= 0; i--)
        {
            Division * division = divisions[i];
            if (permanently || !division->isHidden())
                this->remove(division->getId(), permanently, storeAction, message);
        }

        // Propagation aux mods associés
        EltID id2(elementInstMod, id.indexSf2, id.indexElt, 0, 0);
        QVector<Modulator*> mods = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->getMods().values();
        for (int i = mods.count() - 1; i >= 0; i--)
        {
            Modulator * mod = mods[i];
            id2.indexMod = mod->_id;
            if (permanently || !mod->isHidden())
                this->remove(id2, permanently, storeAction, message);
        }

        // Suppression des gens
        supprGenAndStore(id, storeAction);

        // Delete or hide the instrument?
        if (permanently)
            _soundfonts->getSoundfont(id.indexSf2)->deleteInstrument(id.indexElt);
        else
            _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->setHidden(true);
    }break;
    case elementPrst:{
        // Propagation aux instruments liés
        QVector<Division*> divisions = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivisions().values();
        for (int i = divisions.count() - 1; i >= 0; i--)
        {
            Division * division = divisions[i];
            if (permanently || !division->isHidden())
                this->remove(division->getId(), permanently, storeAction, message);
        }

        // Propagation aux mods associés
        EltID id2(elementPrstMod, id.indexSf2, id.indexElt, 0, 0);
        QVector<Modulator*> mods = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->getMods().values();
        for (int i = mods.count() - 1; i >= 0; i--)
        {
            Modulator * mod = mods[i];
            id2.indexMod = mod->_id;
            if (permanently || !mod->isHidden())
                this->remove(id2, permanently, storeAction, message);
        }

        // Suppression des gens
        supprGenAndStore(id, storeAction);

        // Delete or hide the preset?
        if (permanently)
            _soundfonts->getSoundfont(id.indexSf2)->deletePreset(id.indexElt);
        else
            _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->setHidden(true);
    }break;
    case elementInstSmpl:{
        // Propagation aux mods associés
        EltID id2(elementInstSmplMod, id.indexSf2, id.indexElt, id.indexElt2, 0);
        QVector<Modulator*> mods = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->getMods().values();
        for (int i = mods.count() - 1; i >= 0; i--)
        {
            Modulator * mod = mods[i];
            id2.indexMod = mod->_id;
            if (permanently || !mod->isHidden())
                this->remove(id2, permanently, storeAction, message);
        }

        // Suppression des gens
        supprGenAndStore(id, storeAction);

        // Delete or hide the InstSmpl?
        if (permanently)
            _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->deleteDivision(id.indexElt2);
        else
            _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->setHidden(true);
    }break;
    case elementPrstInst:{
        // Propagation aux mods associés
        EltID id2(elementPrstInstMod, id.indexSf2, id.indexElt, id.indexElt2, 0);
        QVector<Modulator*> mods = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->getMods().values();
        for (int i = mods.count() - 1; i >= 0; i--)
        {
            Modulator * mod = mods[i];
            id2.indexMod = mod->_id;
            if (permanently || !mod->isHidden())
                this->remove(id2, permanently, storeAction, message);
        }

        // Suppression des gens
        supprGenAndStore(id, storeAction);

        // Delete or hide the PrstInst?
        if (permanently)
            _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->deleteDivision(id.indexElt2);
        else
            _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->setHidden(true);
    }break;
    case elementInstMod: case elementPrstMod: case elementInstSmplMod: case elementPrstInstMod: case elementSf2Mod:{
        // suppression d'un mod
        Division *bag = nullptr;
        switch (id.typeElement)
        {
        case elementSf2Mod:
            bag = _soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision();
            break;
        case elementInstMod:
            // d'un instrument
            bag = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision();
            break;
        case elementPrstMod:
            // d'un preset
            bag = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision();
            break;
        case elementInstSmplMod:
            // d'un sample lié à un instrument
            bag = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
            break;
        case elementPrstInstMod:
            // d'un instrument lié à un prst
            bag = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
            break;
        default:
            break;
        }

        // If the destination of a modulator is the modulator to delete, remove the link
        foreach (Modulator * mod, bag->getMods().values())
        {
            if (mod->_data.destOper - 32768 == id.indexMod)
            {
                EltID id2 = id;
                id2.indexMod = mod->_id;
                this->disconnectModulator(id2);
            }
        }

        // Delete or hide the mod
        if (permanently)
            bag->deleteMod(id.indexMod);
        else
            bag->getMod(id.indexMod)->setHidden(true);
    }break;
    default:
        return 1;
    }

    // Create and store the action
    if (storeAction)
    {
        Action *action = new Action();
        action->typeAction = Action::TypeRemoval;
        action->id = id;
        this->_undoRedo->add(action);
    }

    return 0;
}

void SoundfontManager::supprGenAndStore(EltID id, int storeAction)
{
    Division *division = nullptr;
    switch (id.typeElement)
    {
    case elementInst:
        division = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision();
        break;
    case elementPrst:
        division = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision();
        break;
    case elementInstSmpl:
        division = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        break;
    case elementPrstInst:
        division = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        break;
    default:
        return;
    }

    for (int i = 0; i < GENERATOR_COUNT; i++)
    {
        if (division->isSet((AttributeType)i))
        {
            // Create and store an action
            if (storeAction)
            {
                Action * action = new Action();
                action->typeAction = Action::TypeChangeToDefault;
                action->id = id;
                action->champ = (AttributeType)i;
                action->vOldValue = division->getGen((AttributeType)i);
                _undoRedo->add(action);
            }

            division->resetGen((AttributeType)i);
        }
    }
}

int SoundfontManager::set(EltID id, AttributeType champ, AttributeValue value)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(id))
        return 1;
    bool storeAction = true;

    AttributeValue oldValue;
    oldValue.wValue = 0;
    int defaultValue = 0;

    // Type d'élément à modifier
    switch (id.typeElement)
    {
    case elementSf2:{
        // Modification d'un SF2
        Soundfont *tmp = _soundfonts->getSoundfont(id.indexSf2);
        switch (champ)
        {
        case champ_format:
            oldValue.wValue = static_cast<quint16>(tmp->_format);
            tmp->_format = static_cast<SoundfontFormat>(value.wValue); break;
        case champ_IFIL:
            oldValue.sfVerValue = tmp->_IFIL;
            tmp->_IFIL = value.sfVerValue; break;
        case champ_IVER:
            oldValue.sfVerValue = tmp->_IVER;
            tmp->_IVER = value.sfVerValue; break;
        case champ_wBpsInit:
            oldValue.wValue = tmp->_wBpsInit;
            tmp->_wBpsInit = value.wValue; break;
        case champ_wBpsSave:
            oldValue.wValue = tmp->_wBpsSave;
            tmp->_wBpsSave = value.wValue; break;
        case champ_customDefaultMods:
            oldValue.wValue = tmp->hasCustomDefaultModulators() ? 1 : 0;
            tmp->setCustomDefaultModulators(value.wValue != 0); break;
        case champ_extendedLimits:
            oldValue.wValue = tmp->_extendedLimits ? 1 : 0;
            tmp->_extendedLimits = (value.wValue != 0); break;
        default:
            break;
        }
    }break;
    case elementSmpl:{
        // Modification d'un sample
        Smpl *tmp = _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt);
        switch (champ)
        {
        case champ_dwLength:
            oldValue.dwValue = tmp->_sound.getUInt32(champ_dwLength);
            tmp->_sound.set(champ_dwLength, value); break;
        case champ_dwStartLoop:
            oldValue.dwValue = tmp->_sound.getUInt32(champ_dwStartLoop);
            tmp->_sound.set(champ_dwStartLoop, value); break;
        case champ_dwEndLoop:
            oldValue.dwValue = tmp->_sound.getUInt32(champ_dwEndLoop);
            tmp->_sound.set(champ_dwEndLoop, value); break;
        case champ_dwSampleRate:
            oldValue.dwValue = tmp->_sound.getUInt32(champ_dwSampleRate);
            tmp->_sound.set(champ_dwSampleRate, value); break;
        case champ_byOriginalPitch:
            oldValue.bValue = tmp->_sound.getUInt32(champ_byOriginalPitch);
            tmp->_sound.set(champ_byOriginalPitch, value);
            _parameterForCustomizingKeyboardChanged = true;
            break;
        case champ_chPitchCorrection:
            oldValue.cValue = tmp->_sound.getInt32(champ_chPitchCorrection);
            tmp->_sound.set(champ_chPitchCorrection, value); break;
        case champ_wSampleLink:
            oldValue.dwValue = tmp->_dwSampleLink;
            tmp->_dwSampleLink = value.dwValue; break;
        case champ_sfSampleType:
            oldValue.sfLinkValue = tmp->_sfSampleType;
            tmp->_sfSampleType = value.sfLinkValue; break;
        case champ_bpsFile:
            oldValue.wValue = tmp->_sound.getUInt32(champ_bpsFile);
            tmp->_sound.set(champ_bpsFile, value); break;
        case champ_wChannel:
            oldValue.wValue = tmp->_sound.getUInt32(champ_wChannel);
            tmp->_sound.set(champ_wChannel, value); break;
        case champ_wChannels:
            oldValue.wValue = tmp->_sound.getUInt32(champ_wChannels);
            tmp->_sound.set(champ_wChannels, value); break;
        default:
            break;
        }
    }break;
    case elementInst:{
        // Update an instrument
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        switch (champ)
        {
        case champ_mute:
            storeAction = false;
            break;
        case champ_alwaysPlayed:
            tmp->setAlwaysPlay(value.bValue > 0);
            storeAction = false;
            break;
        default:
            if (!tmp->getGlobalDivision()->isSet(champ))
                defaultValue = 1;
            oldValue = tmp->getGlobalDivision()->getGen(champ);
            tmp->getGlobalDivision()->setGen(champ, value);
            if (champ == champ_overridingRootKey || champ == champ_keyRange)
                _parameterForCustomizingKeyboardChanged = true;
            break;
        }
    }break;
    case elementPrst:{
        // Update a preset
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        switch (champ)
        {
        case champ_wPreset: case champ_wBank:
            oldValue.wValue = tmp->getExtraField(champ);
            tmp->setExtraField(champ, value.wValue);
            break;
        case champ_dwLibrary: case champ_dwGenre: case champ_dwMorphology:
            oldValue.dwValue = tmp->getExtraField(champ);
            tmp->setExtraField(champ, value.dwValue);
            break;
        case champ_mute:
            storeAction = false;
            break;
        case champ_alwaysPlayed:
            tmp->setAlwaysPlay(value.bValue > 0);
            storeAction = false;
            break;
        default:
            if (!tmp->getGlobalDivision()->isSet(champ))
                defaultValue = 1;
            oldValue = tmp->getGlobalDivision()->getGen(champ);
            tmp->getGlobalDivision()->setGen(champ, value);
            if (champ == champ_overridingRootKey || champ == champ_keyRange)
                _parameterForCustomizingKeyboardChanged = true;
            break;
        }
    }break;
    case elementInstSmpl:{
        // Modification of a sample linked to an instrument
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        switch (champ)
        {
        case champ_mute:
            tmp->setMute(value.bValue > 0);
            storeAction = false;
            break;
        case champ_alwaysPlayed:
            storeAction = false;
            break;
        default:
            if (!tmp->isSet(champ))
                defaultValue = 1;
            oldValue = tmp->getGen(champ);
            tmp->setGen(champ, value);
            if (champ == champ_overridingRootKey || champ == champ_keyRange)
                _parameterForCustomizingKeyboardChanged = true;
            break;
        }
    }break;
    case elementPrstInst:{
        // Modification of an instrument linked to a preset
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        switch (champ)
        {
        case champ_mute:
            tmp->setMute(value.bValue > 0);
            storeAction = false;
            break;
        case champ_alwaysPlayed:
            storeAction = false;
            break;
        default:
            if (!tmp->isSet(champ))
                defaultValue = 1;
            oldValue = tmp->getGen(champ);
            tmp->setGen(champ, value);
            if (champ == champ_overridingRootKey || champ == champ_keyRange)
                _parameterForCustomizingKeyboardChanged = true;
        }
    }break;
    case elementInstMod: case elementPrstMod: case elementInstSmplMod: case elementPrstInstMod: case elementSf2Mod:{
        // Update a mod
        Modulator *tmp = nullptr;
        switch (id.typeElement)
        {
        case elementSf2Mod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision()->getMod(id.indexMod); break;
        case elementInstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->getMod(id.indexMod); break;
        case elementPrstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->getMod(id.indexMod); break;
        case elementInstSmplMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod); break;
        case elementPrstInstMod:
            tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod); break;
        default:
            break;
        }

        switch (champ)
        {
        case champ_sfModSrcOper:
            oldValue.sfModValue = tmp->_data.srcOper;
            tmp->_data.srcOper = value.sfModValue;
            break;
        case champ_sfModDestOper:
            oldValue.wValue = tmp->_data.destOper;
            tmp->_data.destOper = value.wValue;
            break;
        case champ_modAmount:
            oldValue.shValue = tmp->_data.amount;
            tmp->_data.amount = value.shValue;
            break;
        case champ_sfModAmtSrcOper:
            oldValue.sfModValue = tmp->_data.amtSrcOper;
            tmp->_data.amtSrcOper = value.sfModValue;
            break;
        case champ_sfModTransOper:
            oldValue.sfTransValue = tmp->_data.transOper;
            tmp->_data.transOper = value.sfTransValue;
            break;
        case champ_indexMod:
            oldValue.wValue = tmp->_data.index;
            tmp->_data.index = value.wValue;
            break;
        case champ_modExtended:
            oldValue.dwValue = tmp->_data.extension.isSet ? 1 : 0;
            tmp->_data.extension.isSet = (value.dwValue != 0);
            break;
        case champ_modSrcCurve:
            oldValue.dwValue = tmp->_data.extension.srcCurve;
            tmp->_data.extension.srcCurve = value.dwValue;
            break;
        case champ_modAmtSrcCurve:
            oldValue.dwValue = tmp->_data.extension.amtSrcCurve;
            tmp->_data.extension.amtSrcCurve = value.dwValue;
            break;
        case champ_modReserved1:
            oldValue.dwValue = tmp->_data.extension.reserved[0];
            tmp->_data.extension.reserved[0] = value.dwValue;
            break;
        case champ_modReserved2:
            oldValue.dwValue = tmp->_data.extension.reserved[1];
            tmp->_data.extension.reserved[1] = value.dwValue;
            break;
        default:
            break;
        }
    }break;
    default:
        break;
    }

    if (storeAction)
    {
        // Create and store the action
        Action *action = new Action();
        if (defaultValue)
            action->typeAction = Action::TypeChangeFromDefault;
        else
            action->typeAction = Action::TypeUpdate;
        action->id = id;
        action->champ = champ;
        action->vOldValue = oldValue;
        action->vNewValue = value;
        this->_undoRedo->add(action);
    }

    return 0;
}

int SoundfontManager::set(EltID id, AttributeType champ, QString qStr)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(id))
        return 1;

    QString qOldStr = "";

    // Type of element to edit
    switch (id.typeElement)
    {
    case elementSf2:{
        // Editing of a sf2
        Soundfont *tmp = _soundfonts->getSoundfont(id.indexSf2);
        const int maxLength = tmp->_format == FORMAT_SFE ? -1 : 255; // No limit in an SFe file
        switch (champ)
        {
        case champ_name:
            qOldStr = tmp->_INAM;
            qStr = qStr.left(maxLength < 0 ? -1 : 256);
            tmp->_INAM = qStr;
            tmp->_nameSort = Utils::removeAccents(tmp->_INAM).toLower();
            break;
        case champ_ISNG:
            qOldStr = tmp->_ISNG;
            tmp->_ISNG = qStr.left(maxLength); break;
        case champ_IROM:
            qOldStr = tmp->_IROM;
            tmp->_IROM = qStr.left(255); break;
        case champ_ICRD:
            qOldStr = tmp->_ICRD;
            tmp->_ICRD = qStr.left(maxLength); break;
        case champ_IENG:
            qOldStr = tmp->_IENG;
            tmp->_IENG = qStr.left(maxLength); break;
        case champ_IPRD:
            qOldStr = tmp->_IPRD;
            tmp->_IPRD = qStr.left(maxLength); break;
        case champ_ICOP:
            qOldStr = tmp->_ICOP;
            tmp->_ICOP = qStr.left(maxLength); break;
        case champ_ICMT:
            qOldStr = tmp->_ICMT;
            tmp->_ICMT = qStr.left(maxLength < 0 ? -1 : 65535); break;
        case champ_ISFT:
            qOldStr = tmp->_ISFT;
            tmp->_ISFT = qStr.left(maxLength); break;
        case champ_filenameInitial:
            qOldStr = tmp->_fileNameInitial;
            tmp->_fileNameInitial = qStr; break;
        case champ_filenameForData:
            qOldStr = tmp->_fileNameForData;
            tmp->_fileNameForData = qStr; break;
        case champ_curves:
            qOldStr = Soundfont::curvesToString(tmp->getCurves());
            tmp->setCurves(qStr); break;
        default:
            break;
        }
    }break;
    case elementSmpl:{
        // Editing of a sample
        qStr = qStr.trimmed();
        Smpl *tmp = _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt);
        switch (champ)
        {
        case champ_name:
            qOldStr = tmp->getName();
            qStr = _soundfonts->getSoundfont(id.indexSf2)->limitName(qStr);
            tmp->setName(qStr);
            break;
        case champ_filenameForData:
            qOldStr = tmp->_sound.getFileName();
            tmp->_sound.setFileName(qStr);
            if (!tmp->_sound.getError().isEmpty())
                emit errorEncountered(tmp->_sound.getError());
            break;
        default:
            break;
        }
    }break;
    case elementInst:{
        qStr = qStr.trimmed();
        // Modification d'un instrument
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        switch (champ)
        {
        case champ_name:
            // Modification du nom d'un instrument
            qOldStr = tmp->getName();
            qStr = _soundfonts->getSoundfont(id.indexSf2)->limitName(qStr);
            tmp->setName(qStr);
            break;
        default:
            break;
        }
    }break;
    case elementPrst:{
        qStr = qStr.trimmed();
        // Modification d'un preset
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        switch (champ)
        {
        case champ_name:
            // Modification du nom d'un preset
            qOldStr = tmp->getName();
            qStr = _soundfonts->getSoundfont(id.indexSf2)->limitName(qStr);
            tmp->setName(qStr);
            break;
        default:
            break;
        }
    }break;
    default:
        break;
    }

    // Generators kept but not used (SFe), of a division or of a global division
    if (champ == champ_unusedGenerators)
    {
        Division * division = getDivision(id);
        if (division == nullptr)
            return 1;
        qOldStr = division->getUnusedGenerators();
        division->setUnusedGenerators(qStr);
    }

    // Create and store the action
    Action *action = new Action();
    action->typeAction = Action::TypeUpdate;
    action->id = id;
    action->champ = champ;
    action->qOldValue = qOldStr;
    action->qNewValue = qStr;
    this->_undoRedo->add(action);

    return 0;
}

int SoundfontManager::setData(EltID idSmpl, QVector<float> data)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(idSmpl))
        return 1;
    Sound* sound = &_soundfonts->getSoundfont(idSmpl.indexSf2)->getSample(idSmpl.indexElt)->_sound;

    // Create an action for the data
    Action* action = new Action();
    action->id = idSmpl;
    action->champ = champ_sampleData;
    if (sound->isRawDataUnchanged())
    {
        action->typeAction = Action::TypeChangeFromDefault;

        // Store current raw data
        char* rawData;
        quint32 rawDataLength;
        sound->getRawData(rawData, rawDataLength);

        Action* action2 = new Action();
        action2->typeAction = Action::TypeChangeToDefault;
        action2->id = idSmpl;
        action2->champ = champ_sampleRawData;
        action2->bOldValue = QByteArray(rawData, rawDataLength);
        action2->qOldValue = QString::number(sound->getContainerLength());
        // action2->bNewValue remains empty
        this->_undoRedo->add(action2);
    }
    else
    {
        action->typeAction = Action::TypeUpdate;
        QVector<float> oldData = sound->getDataFloat(false);
        action->bOldValue = QByteArray(
            reinterpret_cast<const char*>(oldData.constData()),
            sizeof(float) * oldData.size());
    }

    // Update sample data
    action->bNewValue = QByteArray(
        reinterpret_cast<const char*>(data.constData()),
        sizeof(float) * data.size());
    sound->setDataFloat(data);
    this->_undoRedo->add(action);

    return 0;
}

int SoundfontManager::setRawData(EltID idSmpl, QByteArray data, qint64 containerLength)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(idSmpl))
        return 1;
    Sound* sound = &_soundfonts->getSoundfont(idSmpl.indexSf2)->getSample(idSmpl.indexElt)->_sound;

    // Create an action for the raw data
    Action* action = new Action();
    action->id = idSmpl;
    action->champ = champ_sampleRawData;
    if (sound->isRawDataUnchanged())
    {
        action->typeAction = Action::TypeUpdate;
        char* rawData;
        quint32 rawDataLength;
        sound->getRawData(rawData, rawDataLength);
        action->bOldValue = QByteArray(rawData, rawDataLength);
        action->qOldValue = QString::number(sound->getContainerLength());
    }
    else
    {
        action->typeAction = Action::TypeChangeFromDefault;

        // Store current data
        Action* action2 = new Action();
        action2->typeAction = Action::TypeChangeToDefault;
        action2->id = idSmpl;
        action2->champ = champ_sampleData;
        QVector<float> oldData = sound->getDataFloat(false);
        action2->bOldValue = QByteArray(
            reinterpret_cast<const char*>(oldData.constData()),
            sizeof(float) * oldData.size());
        // action2->bNewValue remains empty
        this->_undoRedo->add(action2);
    }

    // Update sample raw data
    action->bNewValue = data;
    action->qNewValue = QString::number(containerLength);
    sound->setRawData(data.constData(), data.size(), containerLength);
    this->_undoRedo->add(action);

    return 0;
}

void SoundfontManager::reset(EltID id, AttributeType champ)
{
    QMutexLocker locker(&_mutex);
    if (!this->isValid(id))
        return;

    AttributeValue oldValue;
    switch (id.typeElement)
    {
    case elementInst:{
        // Reset an instrument property
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        if (!tmp->getGlobalDivision()->isSet(champ))
            return;

        oldValue = tmp->getGlobalDivision()->getGen(champ);
        tmp->getGlobalDivision()->resetGen(champ);
    }break;
    case elementPrst:{
        // Reset a preset property
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        if (!tmp->getGlobalDivision()->isSet(champ))
            return;

        oldValue = tmp->getGlobalDivision()->getGen(champ);
        tmp->getGlobalDivision()->resetGen(champ);
    }break;
    case elementInstSmpl:{
        // Reset a property of a sample linked to an instrument
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        if (!tmp->isSet(champ))
            return;

        oldValue = tmp->getGen(champ);
        tmp->resetGen(champ);
    }break;
    case elementPrstInst:{
        // Reset a property of an instrument linked to a preset
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        if (!tmp->isSet(champ))
            return;

        oldValue = tmp->getGen(champ);
        tmp->resetGen(champ);
    }break;
    default:
        return;
    }

    if (champ == champ_overridingRootKey || champ == champ_keyRange)
        _parameterForCustomizingKeyboardChanged = true;

    // Create and store the action
    Action *action = new Action();
    action->typeAction = Action::TypeChangeToDefault;
    action->id = id;
    action->champ = champ;
    action->vOldValue = oldValue;
    _undoRedo->add(action);
}

void SoundfontManager::simplify(EltID id, AttributeType champ)
{
    QMutexLocker locker(&_mutex);
    EltID idElement = id;
    if (id.typeElement == elementInst || id.typeElement == elementInstSmpl)
    {
        idElement.typeElement = elementInstSmpl;
        id.typeElement = elementInst;
    }
    else if (id.typeElement == elementPrst || id.typeElement == elementPrstInst)
    {
        idElement.typeElement = elementPrstInst;
        id.typeElement = elementPrst;
    }
    else
        return;

    // Default value
    AttributeValue defaultValue;
    bool hasDefaultValue = this->isSet(id, champ);
    if (hasDefaultValue)
        defaultValue = this->get(id, champ);

    bool withValue = false;
    AttributeValue valeur;
    foreach (int i, this->getSiblings(idElement))
    {
        idElement.indexElt2 = i;
        if (this->isSet(idElement, champ))
        {
            if (!withValue)
            {
                valeur = this->get(idElement, champ);
                withValue = true;
            }
            else if (valeur.dwValue != this->get(idElement, champ).dwValue)
                return;
        }
        else if (hasDefaultValue)
        {
            if (!withValue)
            {
                valeur = defaultValue;
                withValue = true;
            }
            else if (valeur.dwValue != defaultValue.dwValue)
                return;
        }
        else // Nothing set, return
            return;
    }

    if (withValue)
    {
        foreach (int i, this->getSiblings(idElement))
        {
            idElement.indexElt2 = i;
            this->reset(idElement, champ);
        }

        // Either reset the global value if the value is the default one, or set the global value
        AttributeValue defValue = Attribute::getDefaultStoredValue(champ, id.typeElement == elementPrst);
        if (defValue.dwValue == valeur.dwValue)
            this->reset(id, champ);
        else
            this->set(id, champ, valeur);
    }
}

int SoundfontManager::display(EltID id)
{
    if (!this->isValid(id, true))
        return 1;

    // Type d'élément à afficher (suite à une suppression non définitive)
    switch (id.typeElement)
    {
    case elementSf2: break;
    case elementSmpl:{
        // affichage d'un sample
        Smpl *tmp = _soundfonts->getSoundfont(id.indexSf2)->getSample(id.indexElt);
        tmp->setHidden(false);
    }break;
    case elementInst:{
        // affichage d'un instrument
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt);
        tmp->setHidden(false);
    }break;
    case elementPrst:{
        // affichage d'un preset
        InstPrst *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt);
        tmp->setHidden(false);
    }break;
    case elementInstSmpl:{
        // affichage d'un sample lié à un instrument
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2);
        tmp->setHidden(false);
    }break;
    case elementPrstInst:{
        // affichage d'un instrument lié à un preset
        Division *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2);
        tmp->setHidden(false);
    }break;
    case elementInstMod:{
        // affichage d'un mod d'un instrument
        Modulator *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getGlobalDivision()->getMod(id.indexMod);
        tmp->setHidden(false);
    }break;
    case elementPrstMod:{
        // affichage d'un mod d'un preset
        Modulator *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getGlobalDivision()->getMod(id.indexMod);
        tmp->setHidden(false);
    }break;
    case elementInstSmplMod:{
        // affichage d'un mod d'un sample lié à un instrument
        Modulator *tmp = _soundfonts->getSoundfont(id.indexSf2)->getInstrument(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod);
        tmp->setHidden(false);
    }break;
    case elementPrstInstMod:{
        // affichage d'un mod d'un instrument lié à un preset
        Modulator *tmp = _soundfonts->getSoundfont(id.indexSf2)->getPreset(id.indexElt)->getDivision(id.indexElt2)->getMod(id.indexMod);
        tmp->setHidden(false);
    }break;
    case elementSf2Mod:{
        Modulator *tmp = _soundfonts->getSoundfont(id.indexSf2)->getDefaultModulatorDivision()->getMod(id.indexMod);
        tmp->setHidden(false);
    }break;
    default:
        break;
    }
    return 0;
}

bool SoundfontManager::isValid(EltID &id, bool acceptHidden, bool justCheckParentLevel)
{
    QMutexLocker locker(&_mutex);
    if (id.typeElement < elementSf2 || id.typeElement > elementSf2Mod)
        return false;

    // First level: sf2, rootSmpl, rootInst, rootPrst
    if (id.typeElement == elementSf2 || id.typeElement == elementRootSmpl ||
            id.typeElement == elementRootInst || id.typeElement == elementRootPrst)
    {
        if (id.indexSf2 < 0 || justCheckParentLevel)
            return true;
    }
    Soundfont *sf2Tmp = _soundfonts->getSoundfont(id.indexSf2);
    if (sf2Tmp == nullptr)
        return false;
    if (id.typeElement == elementSf2 || id.typeElement == elementRootSmpl ||
            id.typeElement == elementRootInst || id.typeElement == elementRootPrst)
        return true;

    // Default modulator of the soundfont
    if (id.typeElement == elementSf2Mod)
    {
        if (id.indexMod < 0 || justCheckParentLevel)
            return true;
        Modulator * mod = sf2Tmp->getDefaultModulatorDivision()->getMod(id.indexMod);
        return mod != nullptr && (!mod->isHidden() || acceptHidden);
    }

    // Second level: smpl, inst, prst
    if (id.typeElement == elementSmpl || id.typeElement == elementInst || id.typeElement == elementPrst)
    {
        if (id.indexElt < 0 || justCheckParentLevel)
            return true;
    }

    // Sample?
    if (id.typeElement == elementSmpl)
    {
        Smpl * smpl = sf2Tmp->getSample(id.indexElt);
        return smpl != nullptr && (!smpl->isHidden() || acceptHidden);
    }

    // Instrument or preset?
    InstPrst * instPrst = nullptr;
    if (id.typeElement == elementInst || id.typeElement == elementInstSmpl ||
            id.typeElement == elementInstMod || id.typeElement == elementInstSmplMod ||
            id.typeElement == elementInstGen || id.typeElement == elementInstSmplGen)
        instPrst = sf2Tmp->getInstrument(id.indexElt);
    else
        instPrst = sf2Tmp->getPreset(id.indexElt);
    if (instPrst == nullptr || (instPrst->isHidden() && !acceptHidden))
        return false;
    if (id.typeElement == elementInst || id.typeElement == elementPrst)
        return true;

    // Higher levels: in the global division or in local division
    if (id.typeElement == elementInstSmpl || id.typeElement == elementInstSmplMod || id.typeElement == elementInstSmplGen ||
            id.typeElement == elementPrstInst || id.typeElement == elementPrstInstMod || id.typeElement == elementPrstInstGen)
    {
        if (id.typeElement == elementInstSmpl || id.typeElement == elementPrstInst)
        {
            if (id.indexElt2 < 0 || justCheckParentLevel)
                return true;
        }
        Division * div = instPrst->getDivision(id.indexElt2);
        if (div == nullptr || (div->isHidden() && !acceptHidden))
            return false;
        if (id.typeElement == elementInstSmpl || id.typeElement == elementPrstInst)
            return true;

        // Last level: mod or gen
        if (id.indexMod < 0 || justCheckParentLevel)
            return true;

        // Check mods?
        if (id.typeElement == elementInstSmplMod || id.typeElement == elementPrstInstMod)
        {
            Modulator * mod = div->getMod(id.indexMod);
            return mod != nullptr && (!mod->isHidden() || acceptHidden);
        }

        // Gens: based on the count only
        int genCount = 0;
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                genCount++;
        return id.indexMod < genCount;
    }
    else if (id.typeElement == elementInstMod || id.typeElement == elementInstGen ||
             id.typeElement == elementPrstMod || id.typeElement == elementPrstGen)
    {
        if (id.indexMod < 0 || justCheckParentLevel)
            return true;
        Division * div = instPrst->getGlobalDivision();

        // Check mods?
        if (id.typeElement == elementInstMod || id.typeElement == elementPrstMod)
        {
            Modulator * mod = div->getMod(id.indexMod);
            return mod != nullptr && (!mod->isHidden() || acceptHidden);
        }

        // Gens: based on the count only
        int genCount = 0;
        for (int i = 0; i < GENERATOR_COUNT; i++)
            if (div->isSet((AttributeType)i))
                genCount++;
        return id.indexMod < genCount;
    }

    // Not possible to be here
    return false;
}

void SoundfontManager::firstAvailablePresetBank(EltID id, int &nBank, int &nPreset)
{
    QMutexLocker locker(&_mutex);
    if (nBank != -1 && nPreset != -1)
    {
        // bank et preset par défaut disponibles ?
        if (isAvailable(id, nBank, nPreset))
            return;
    }
    nBank = -2;
    nPreset = -1;
    int nBankParcours = 0;
    int nPresetParcours = 0;
    do
    {
        if (isAvailable(id, nBankParcours, nPresetParcours))
        {
            nBank = nBankParcours;
            nPreset = nPresetParcours;
        }
        else
        {
            nPresetParcours++;
            if (nPresetParcours > 127)
            {
                nPresetParcours = 0;
                nBankParcours++;
                if (nBankParcours > 127)
                    nBank = -1;
            }
        }
    }
    while (nBank == -2);
}

int SoundfontManager::closestAvailablePreset(EltID id, quint16 wBank, quint16 wPreset)
{
    QMutexLocker locker(&_mutex);
    return ISoundfontBuilder::findClosestAvailablePreset(wPreset, [this, id, wBank](int preset) {
        return isAvailable(id, wBank, static_cast<quint16>(preset));
    });
}

bool SoundfontManager::isBankLsbUsed(EltID id)
{
    QMutexLocker locker(&_mutex);
    Soundfont * soundfont = _soundfonts->getSoundfont(id.indexSf2);
    return soundfont != nullptr && soundfont->isBankLsbUsed();
}

bool SoundfontManager::isAvailable(EltID id, quint16 wBank, quint16 wPreset)
{
    QMutexLocker locker(&_mutex);
    id.typeElement = elementPrst;
    foreach (int i, this->getSiblings(id))
    {
        id.indexElt = i;
        if (this->get(id, champ_wBank).wValue == wBank &&
                this->get(id, champ_wPreset).wValue == wPreset)
            return false;
    }
    return true;
}

int SoundfontManager::sortDivisions(EltID id1, EltID id2, int sortType)
{
    int result = 0;

    switch (sortType)
    {
    case 1:
        // Sort by velocity, by key, alphabetically
        if ((result = compareVelocity(id1, id2)) == 0)
            if ((result = compareKey(id1, id2)) == 0)
                result = compareName(id1, id2);
        break;
    case 2:
        // Sort alphabetically, by key, by velocity
        if ((result = compareName(id1, id2)) == 0)
            if ((result = compareKey(id1, id2)) == 0)
                result = compareVelocity(id1, id2);
        break;
    case 3:
        // Sort by id
        if (id1.indexElt2 < id2.indexElt2)
            result = -1;
        else if (id1.indexElt2 > id2.indexElt2)
            result = 1;
        break;
    default:
        // Sort by key, by velocity, alphabetically
        if ((result = compareKey(id1, id2)) == 0)
            if ((result = compareVelocity(id1, id2)) == 0)
                result = compareName(id1, id2);
        break;
    }

    return result;
}

int SoundfontManager::compareKey(EltID idDiv1, EltID idDiv2)
{
    int lKey1 = this->get(idDiv1, champ_keyRange).rValue.byLo;
    int lKey2 = this->get(idDiv2, champ_keyRange).rValue.byLo;
    if (lKey1 != lKey2)
        return (lKey1 < lKey2) ? -1 : 1;
    return 0;
}

int SoundfontManager::compareVelocity(EltID idDiv1, EltID idDiv2)
{
    int lVel1 = this->get(idDiv1, champ_velRange).rValue.byLo;
    int lVel2 = this->get(idDiv2, champ_velRange).rValue.byLo;
    if (lVel1 != lVel2)
        return (lVel1 < lVel2) ? -1 : 1;
    return 0;
}

int SoundfontManager::compareName(EltID idDiv1, EltID idDiv2)
{
    AttributeType champId = (idDiv1.typeElement == elementInstSmpl ? champ_sampleID : champ_instrument);
    ElementType divisionType = (idDiv1.typeElement == elementInstSmpl ? elementSmpl : elementInst);
    QString name1 = this->getQstr(EltID(divisionType, idDiv1.indexSf2, this->get(idDiv1, champId).dwValue), champ_nameSort);
    QString name2 = this->getQstr(EltID(divisionType, idDiv2.indexSf2, this->get(idDiv2, champId).dwValue), champ_nameSort);
    if (name1 != name2)
        return Utils::naturalOrder(name1, name2);
    return 0;
}

void SoundfontManager::loadAllSamples(int sf2Index)
{
    QMutexLocker locker(&_mutex);

    // Browse all samples
    foreach (Smpl * smplTmp, _soundfonts->getSoundfont(sf2Index)->getSamples().values())
    {
        // And load data in RAM if it's not hidden
        if (!smplTmp->isHidden())
            smplTmp->_sound.loadSample();
    }
}

void SoundfontManager::setSoundfontVersion(int sf2Index, bool isSf3)
{
    EltID id(elementSf2, sf2Index);
    if (this->getFormat(sf2Index) == FORMAT_SFE)
        SfeConversion(this).convertFromSfe(sf2Index, isSf3);
    if (isSf3 == (this->getFormat(sf2Index) == FORMAT_SF3))
        return;

    if (isSf3)
    {
        // Compression is possible in soundfont version 3.00, with a bit depth of 16
        this->setFormatVersion(sf2Index, 3, 0);
        AttributeValue value;
        value.wValue = 16;
        this->set(id, champ_wBpsSave, value);
    }
    else
    {
        // No compression: soundfont version 2.04
        this->setFormatVersion(sf2Index, 2, 4);
    }
}

void SoundfontManager::setFormatVersion(int sf2Index, quint16 major, quint16 minor)
{
    QMutexLocker locker(&_mutex);
    EltID id(elementSf2, sf2Index);
    if (!this->isValid(id))
        return;

    AttributeValue value = this->get(id, champ_IFIL);
    bool isVersion200 = (value.sfVerValue.wMajor == 2 && value.sfVerValue.wMinor == 0);
    if (isVersion200 && (major != 2 || minor != 0) && this->get(id, champ_customDefaultMods).wValue == 0 &&
        this->getVelToFilterType(sf2Index) == VEL_TO_FILTER_NONE)
        this->addDefaultModulatorCompensation(sf2Index, { VEL_TO_FILTER_2_01, VEL_TO_FILTER_2_04 });

    value.sfVerValue.wMajor = major;
    value.sfVerValue.wMinor = minor;
    this->set(id, champ_IFIL, value);

    AttributeValue format;
    format.wValue = static_cast<quint16>(major == 3 ? FORMAT_SF3 : FORMAT_SF2);
    this->set(id, champ_format, format);
}

SoundfontFormat SoundfontManager::getFormat(int sf2Index)
{
    return static_cast<SoundfontFormat>(this->get(EltID(elementSf2, sf2Index), champ_format).wValue);
}

void SoundfontManager::customizeDefaultModulators(int sf2Index, bool isCustom)
{
    QMutexLocker locker(&_mutex);
    EltID id(elementSf2, sf2Index);
    if (!this->isValid(id) || (this->get(id, champ_customDefaultMods).wValue != 0) == isCustom)
        return;

    // The list is not read by the synth while it changes
    AttributeValue value;
    value.wValue = 0;
    this->set(id, champ_customDefaultMods, value);

    EltID idMod(elementSf2Mod, sf2Index);
    foreach (int i, this->getSiblings(idMod))
    {
        idMod.indexMod = i;
        this->remove(idMod);
    }
    if (!isCustom)
        return;

    // Start with the default modulators of the sf2 format
    int number;
    const ModulatorData * modulators = ModulatorData::getDefaultModulators(this->getVelToFilterType(sf2Index), number);
    for (int i = 0; i < number; i++)
    {
        idMod.indexMod = this->add(idMod);
        value.sfModValue = modulators[i].srcOper;
        this->set(idMod, champ_sfModSrcOper, value);
        value.wValue = modulators[i].destOper;
        this->set(idMod, champ_sfModDestOper, value);
        value.shValue = modulators[i].amount;
        this->set(idMod, champ_modAmount, value);
        value.sfModValue = modulators[i].amtSrcOper;
        this->set(idMod, champ_sfModAmtSrcOper, value);
        value.sfTransValue = modulators[i].transOper;
        this->set(idMod, champ_sfModTransOper, value);
    }
    value.wValue = 1;
    this->set(id, champ_customDefaultMods, value);
}

QList<ModulatorData> SoundfontManager::getDefaultModulators(int sf2Index)
{
    QMutexLocker locker(&_mutex);
    QList<ModulatorData> result;
    EltID id(elementSf2, sf2Index);
    if (this->isValid(id) && this->get(id, champ_customDefaultMods).wValue != 0)
    {
        foreach (Modulator * modulator, _soundfonts->getSoundfont(sf2Index)->getDefaultModulatorDivision()->getMods().values())
            if (!modulator->isHidden())
                result << modulator->_data;
    }
    else
    {
        int number;
        const ModulatorData * modulators = ModulatorData::getDefaultModulators(this->getVelToFilterType(sf2Index), number);
        for (int i = 0; i < number; i++)
            result << modulators[i];
    }
    return result;
}

int SoundfontManager::getVelToFilterType(int sf2Index)
{
    int type = CoreSettings::modulatorVelToFilterType();
    if (type != VEL_TO_FILTER_AUTO)
        return type;
    QMutexLocker locker(&_mutex);
    Soundfont * soundfont = _soundfonts->getSoundfont(sf2Index);
    return soundfont == nullptr ? VEL_TO_FILTER_2_04 : soundfont->getVelToFilterType();
}

void SoundfontManager::moveDefaultModulatorsToInstruments(int sf2Index)
{
    QMutexLocker locker(&_mutex);
    EltID idSf2(elementSf2, sf2Index);
    if (!this->isValid(idSf2) || this->get(idSf2, champ_customDefaultMods).wValue == 0)
        return;

    // Default modulators of the sf2 format in its 3 versions, so that every synthesizer plays the same
    this->addDefaultModulatorCompensation(sf2Index, { VEL_TO_FILTER_2_01, VEL_TO_FILTER_2_04, VEL_TO_FILTER_NONE });

    // Back to the default modulators of the sf2 format
    this->customizeDefaultModulators(sf2Index, false);
}

void SoundfontManager::addDefaultModulatorCompensation(int sf2Index, const QList<int> &velToFilterTypes)
{
    // Current default modulators, and the ones of the sf2 format for each type
    QList<ModulatorData> currentList = this->getDefaultModulators(sf2Index);
    QList<QList<ModulatorData> > formatLists;
    foreach (int type, velToFilterTypes)
    {
        int number;
        const ModulatorData * modulators = ModulatorData::getDefaultModulators(type, number);
        QList<ModulatorData> formatList;
        for (int i = 0; i < number; i++)
            formatList << modulators[i];
        formatLists << formatList;
    }

    // Modulators added to the global division of each instrument
    EltID idInst(elementInst, sf2Index);
    foreach (int i, this->getSiblings(idInst))
    {
        EltID idMod(elementInstMod, sf2Index, i);
        QList<ModulatorData> globalModulators;
        foreach (int j, this->getSiblings(idMod))
        {
            idMod.indexMod = j;
            globalModulators << this->getModulator(idMod);
        }

        QList<ModulatorData> modulators;
        foreach (const QList<ModulatorData> &formatList, formatLists)
            foreach (const ModulatorData &modulator, getDefaultModulatorCompensation(currentList, formatList, globalModulators))
                if (!modulators.contains(modulator))
                    modulators << modulator;
        foreach (const ModulatorData &modulator, modulators)
            this->addModulator(idMod, modulator);
    }
}

int SoundfontManager::groupCommonModulatorsAsDefaults(int sf2Index)
{
    QMutexLocker locker(&_mutex);
    EltID idSf2(elementSf2, sf2Index);
    EltID idInst(elementInst, sf2Index);
    if (!this->isValid(idSf2))
        return 0;
    QList<int> instruments = this->getSiblings(idInst);

    // Modulators of the global division of each instrument that can be grouped: not linked, not the target of a link
    // (an identical modulator being then excluded too), the last one being kept if a modulator is repeated (as in the
    // synth). The common ones have the same sources, destination, transform and amount everywhere.
    QList<ModulatorData> common;
    for (int n = 0; n < instruments.count(); n++)
    {
        EltID idMod(elementInstMod, sf2Index, instruments[n]);
        QList<ModulatorData> modulators, excluded;
        QList<int> targets;
        foreach (int j, this->getSiblings(idMod))
        {
            idMod.indexMod = j;
            ModulatorData modulator = this->getModulator(idMod);
            modulators << modulator;
            if (modulator.destOper >= 32768)
                targets << modulator.destOper - 32768;
        }
        QList<ModulatorData> candidates;
        foreach (const ModulatorData &modulator, modulators)
        {
            if (modulator.destOper >= 32768 || (!modulator.srcOper.CC && modulator.srcOper.Index == GC_link) ||
                targets.contains(modulator.index))
                excluded << modulator;
            int index = candidates.indexOf(modulator);
            if (index == -1)
                candidates << modulator;
            else
                candidates[index] = modulator;
        }
        for (int k = candidates.count() - 1; k >= 0; k--)
            if (excluded.contains(candidates[k]))
                candidates.removeAt(k);

        if (n == 0)
            common = candidates;
        else
        {
            for (int k = common.count() - 1; k >= 0; k--)
            {
                int index = candidates.indexOf(common[k]);
                if (index == -1 || candidates[index].amount != common[k].amount)
                    common.removeAt(k);
            }
        }
        if (common.isEmpty())
            return 0;
    }
    if (common.isEmpty())
        return 0;

    // Own list of default modulators (starting with the current ones if it didn't exist), changed by the common
    // modulators: amount replaced, modulator added, or removed if the common amount is 0
    this->customizeDefaultModulators(sf2Index, true);
    AttributeValue value;
    foreach (const ModulatorData &modulator, common)
    {
        bool found = false;
        EltID idDefault(elementSf2Mod, sf2Index);
        foreach (int j, this->getSiblings(idDefault))
        {
            idDefault.indexMod = j;
            if (!(this->getModulator(idDefault) == modulator))
                continue;
            if (modulator.amount == 0 || found)
                this->remove(idDefault);
            else
            {
                value.shValue = modulator.amount;
                this->set(idDefault, champ_modAmount, value);
            }
            found = true;
        }
        if (!found && modulator.amount != 0)
            this->addModulator(idDefault, modulator);
    }

    // Removed from the instruments
    foreach (int i, instruments)
    {
        EltID idMod(elementInstMod, sf2Index, i);
        foreach (int j, this->getSiblings(idMod))
        {
            idMod.indexMod = j;
            if (common.contains(this->getModulator(idMod)))
                this->remove(idMod);
        }
    }

    return common.count();
}

QList<ModulatorData> SoundfontManager::getDefaultModulatorCompensation(const QList<ModulatorData> &sourceDefaults,
                                                                        const QList<ModulatorData> &destDefaults,
                                                                        const QList<ModulatorData> &globalModulators)
{
    // A modulator of the global division replaces an identical default modulator in both soundfonts: nothing to do.
    // Otherwise, the amount of a default modulator missing in a list is 0. When the amounts differ, a copy of the
    // modulator with the amount of the source is added (0 disabling a default modulator of the destination).
    // Linked modulators are not compensated.
    auto isLinked = [](const ModulatorData &modulator) {
        return modulator.destOper >= 32768 || (!modulator.srcOper.CC && modulator.srcOper.Index == GC_link);
    };
    auto amountIn = [](const QList<ModulatorData> &modulators, const ModulatorData &modulator) {
        int index = modulators.lastIndexOf(modulator); // The last one wins, as in the synth
        return index == -1 ? 0 : static_cast<int>(modulators[index].amount);
    };

    QList<ModulatorData> result;
    QList<ModulatorData> candidates = sourceDefaults + destDefaults;
    foreach (ModulatorData modulator, candidates)
    {
        if (isLinked(modulator) || globalModulators.contains(modulator) || result.contains(modulator))
            continue;
        int sourceAmount = amountIn(sourceDefaults, modulator);
        if (sourceAmount == amountIn(destDefaults, modulator))
            continue;
        modulator.amount = static_cast<qint16>(sourceAmount);
        modulator.index = 0;
        result << modulator;
    }
    return result;
}

ModulatorData SoundfontManager::getModulator(EltID idMod)
{
    QMutexLocker locker(&_mutex);
    ModulatorData modulator;
    modulator.srcOper = this->get(idMod, champ_sfModSrcOper).sfModValue;
    modulator.amtSrcOper = this->get(idMod, champ_sfModAmtSrcOper).sfModValue;
    modulator.destOper = this->get(idMod, champ_sfModDestOper).wValue;
    modulator.transOper = this->get(idMod, champ_sfModTransOper).sfTransValue;
    modulator.amount = this->get(idMod, champ_modAmount).shValue;
    modulator.index = static_cast<quint16>(idMod.indexMod);
    modulator.extension.isSet = this->get(idMod, champ_modExtended).dwValue != 0;
    modulator.extension.srcCurve = this->get(idMod, champ_modSrcCurve).dwValue;
    modulator.extension.amtSrcCurve = this->get(idMod, champ_modAmtSrcCurve).dwValue;
    modulator.extension.reserved[0] = this->get(idMod, champ_modReserved1).dwValue;
    modulator.extension.reserved[1] = this->get(idMod, champ_modReserved2).dwValue;
    return modulator;
}

void SoundfontManager::setModulatorExtension(EltID idMod, const ModulatorData::Extension &extension)
{
    // Nothing for most of the modulators: only what changes is stored
    QMutexLocker locker(&_mutex);
    const QPair<AttributeType, quint32> values[] = {
        { champ_modExtended, extension.isSet ? 1 : 0 }, { champ_modSrcCurve, extension.srcCurve },
        { champ_modAmtSrcCurve, extension.amtSrcCurve }, { champ_modReserved1, extension.reserved[0] },
        { champ_modReserved2, extension.reserved[1] }
    };
    for (const QPair<AttributeType, quint32> &pair : values)
    {
        if (this->get(idMod, pair.first).dwValue == pair.second)
            continue;
        AttributeValue value;
        value.dwValue = pair.second;
        this->set(idMod, pair.first, value);
    }
}

int SoundfontManager::addModulator(EltID idMod, const ModulatorData &modulator)
{
    QMutexLocker locker(&_mutex);
    idMod.indexMod = this->add(idMod);
    if (idMod.indexMod < 0)
        return -1;
    AttributeValue value;
    value.sfModValue = modulator.srcOper;
    this->set(idMod, champ_sfModSrcOper, value);
    value.sfModValue = modulator.amtSrcOper;
    this->set(idMod, champ_sfModAmtSrcOper, value);
    value.wValue = modulator.destOper;
    this->set(idMod, champ_sfModDestOper, value);
    value.sfTransValue = modulator.transOper;
    this->set(idMod, champ_sfModTransOper, value);
    value.shValue = modulator.amount;
    this->set(idMod, champ_modAmount, value);
    this->setModulatorExtension(idMod, modulator.extension);
    return idMod.indexMod;
}

void SoundfontManager::copyCurves(int sf2Source, int sf2Dest, ModulatorData &modulator)
{
    QMutexLocker locker(&_mutex);
    if (sf2Source == sf2Dest || !modulator.extension.isSet)
        return;
    const std::vector<SfeCurve> sourceCurves = _soundfonts->getSoundfont(sf2Source)->getCurves();
    std::vector<SfeCurve> curves = _soundfonts->getSoundfont(sf2Dest)->getCurves();
    const size_t initialCount = curves.size();
    auto copyCurve = [&](const SFModulator &source, uint32_t &index) {
        if (source.Type != typeCustom)
            return;
        if (index >= sourceCurves.size())
        {
            index = ModulatorData::Extension::NO_CURVE;
            return;
        }
        const SfeCurve &curve = sourceCurves[index];
        for (index = 0; index < curves.size(); index++)
            if (curves[index].points == curve.points)
                return;
        curves.push_back(curve);
    };
    copyCurve(modulator.srcOper, modulator.extension.srcCurve);
    copyCurve(modulator.amtSrcOper, modulator.extension.amtSrcCurve);
    if (curves.size() > initialCount)
        this->set(EltID(elementSf2, sf2Dest), champ_curves, Soundfont::curvesToString(curves));
}

void SoundfontManager::copyModulators(EltID idModFrom, EltID idModTo)
{
    QMutexLocker locker(&_mutex);

    // Copy everything, the indexes possibly changing (the deleted modulators are not copied)
    QMap<int, int> newIndexes;
    foreach (int i, this->getSiblings(idModFrom))
    {
        idModFrom.indexMod = i;
        ModulatorData modulator = this->getModulator(idModFrom);
        if (this->getFormat(idModFrom.indexSf2) == FORMAT_SFE && this->getFormat(idModTo.indexSf2) == FORMAT_SFE)
            this->copyCurves(idModFrom.indexSf2, idModTo.indexSf2, modulator);
        newIndexes[i] = this->addModulator(idModTo, modulator);
    }

    // Adapt the links
    foreach (int newIndex, newIndexes)
    {
        idModTo.indexMod = newIndex;
        AttributeValue value = this->get(idModTo, champ_sfModDestOper);
        if (value.wValue < 32768)
            continue;
        int target = value.wValue - 32768;
        if (newIndexes.contains(target))
        {
            value.wValue = static_cast<quint16>(32768 + newIndexes[target]);
            this->set(idModTo, champ_sfModDestOper, value);
        }
        else
            this->disconnectModulator(idModTo);
    }
}

void SoundfontManager::disconnectModulator(EltID idMod)
{
    QMutexLocker locker(&_mutex);
    AttributeValue value;
    value.dwValue = 0;
    this->set(idMod, champ_sfModDestOper, value);
    this->set(idMod, champ_modAmount, value);
}

QMap<int, int> SoundfontManager::getDuplicateSamples(int sf2Index)
{
    QMutexLocker locker(&_mutex);
    QMap<int, int> duplicates;
    Soundfont * soundfont = _soundfonts->getSoundfont(sf2Index);
    if (soundfont == nullptr)
        return duplicates;
    const IndexedElementList<Smpl *> &samples = soundfont->getSamples();

    // Samples that can be compared: visible and not in a ROM
    auto isComparable = [&samples](int index) {
        if (index < 0 || index >= samples.indexCount())
            return false;
        Smpl * smpl = samples.atIndex(index);
        return smpl != nullptr && !smpl->isHidden() && smpl->_sfSampleType != linkInvalid && (smpl->_sfSampleType & 0x8000) == 0;
    };

    // Configuration of a sample, compared first since it is cheaper than the data
    auto getConfiguration = [](Smpl * smpl) {
        // The length of compressed data is not known without decompressing them
        quint32 length = smpl->_sound.isRawDataUnchanged() ? 0 : smpl->_sound.getUInt32(champ_dwLength);
        return QString("%1 %2 %3 %4 %5 %6 %7").arg(static_cast<int>(smpl->_sfSampleType)).arg(length)
                .arg(smpl->_sound.getUInt32(champ_dwSampleRate))
                .arg(smpl->_sound.getUInt32(champ_dwStartLoop)).arg(smpl->_sound.getUInt32(champ_dwEndLoop))
                .arg(smpl->_sound.getUInt32(champ_byOriginalPitch)).arg(smpl->_sound.getInt32(champ_chPitchCorrection));
    };

    // Group the samples by configuration
    // A stereo sample is compared along with its linked sample, the link being valid in both directions
    QMap<int, int> linkedIndexes; // -1 for a mono sample
    QMap<QString, QList<int> > groups;
    for (int i = 0; i < samples.indexCount(); i++)
    {
        if (!isComparable(i))
            continue;

        Smpl * smpl = samples.atIndex(i);
        QString configuration = getConfiguration(smpl);
        int linkedIndex = -1;
        if (smpl->_sfSampleType != monoSample)
        {
            linkedIndex = smpl->_dwSampleLink;
            if (linkedIndex == i || !isComparable(linkedIndex) || samples.atIndex(linkedIndex)->_sfSampleType == monoSample ||
                samples.atIndex(linkedIndex)->_dwSampleLink != i)
                continue;
            configuration += "|" + getConfiguration(samples.atIndex(linkedIndex));
        }
        linkedIndexes[i] = linkedIndex;
        groups[configuration] << i;
    }

    // Within each group, gather the samples having the same data
    foreach (QList<int> group, groups)
    {
        if (group.count() < 2)
            continue;

        QMap<QByteArray, QList<int> > identicalSamples;
        foreach (int i, group)
        {
            QByteArray hash = samples.atIndex(i)->_sound.getDataHash();
            if (!hash.isEmpty() && linkedIndexes[i] != -1)
            {
                QByteArray linkedHash = samples.atIndex(linkedIndexes[i])->_sound.getDataHash();
                hash = linkedHash.isEmpty() ? QByteArray() : hash + linkedHash;
            }
            if (!hash.isEmpty())
                identicalSamples[hash] << i;
        }

        // Each sample is a duplicate of the identical sample immediately before
        // A stereo pair is positioned by the first index of its samples
        foreach (QList<int> list, identicalSamples)
        {
            QList<QPair<int, int> > positions; // Position, index
            foreach (int i, list)
                positions << QPair<int, int>(linkedIndexes[i] == -1 ? i : qMin(i, linkedIndexes[i]), i);
            std::sort(positions.begin(), positions.end());

            for (int j = 1; j < positions.count(); j++)
            {
                for (int k = j - 1; k >= 0; k--)
                {
                    if (positions[k].first < positions[j].first)
                    {
                        duplicates[positions[j].second] = positions[k].second;
                        break;
                    }
                }
            }
        }
    }

    return duplicates;
}
