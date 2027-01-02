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

#include "duplicator.h"
#include "sfeconversion.h"
#include "soundfont.h"
#include "soundfonts.h"
#include "soundfontmanager.h"

Duplicator::Duplicator() :
    _sm(SoundfontManager::getInstance()),
    _copieSmpl(DUPLIQUER),
    _copieInst(DUPLIQUER),
    _copiePrst(DUPLIQUER),
    _presetFull(false),
    _displayWarningGlobal(true)
{
    // Initial counts
    EltID id = EltID(elementSf2, -1, -1, -1, -1);
    foreach (int indexSf2, _sm->getSiblings(id))
    {
        id.indexSf2 = indexSf2;
        id.typeElement = elementSmpl;
        _initialSmplIndexes[indexSf2] = _sm->getSiblings(id);
        id.typeElement = elementInst;
        _initialInstIndexes[indexSf2] = _sm->getSiblings(id);
        id.typeElement = elementPrst;
        _initialPrstIndexes[indexSf2] = _sm->getSiblings(id);
    }
}

EltID Duplicator::copy(EltID idSource, EltID idDest)
{
    if (idDest.typeElement != elementSf2 && idDest.typeElement != elementInst &&
            idDest.typeElement != elementInstSmpl && idDest.typeElement != elementRootInst &&
            idDest.typeElement != elementPrst && idDest.typeElement != elementPrstInst &&
            idDest.typeElement != elementRootPrst && idDest.typeElement != elementRootSmpl &&
            idDest.typeElement != elementSmpl)
        return EltID();

    EltID newId;
    if (idSource.indexSf2 == idDest.indexSf2)
    {
        // Link in the same file
        switch (idSource.typeElement)
        {
        case elementSmpl:
            if (idDest.typeElement == elementInst || idDest.typeElement == elementInstSmpl)
                newId = linkSmpl(idSource, idDest);
            break;
        case elementInst:
            if (idDest.typeElement == elementPrst || idDest.typeElement == elementPrstInst)
                newId = linkInst(idSource, idDest);
            else if (idDest.typeElement == elementInst || idDest.typeElement == elementInstSmpl)
            {
                // Copy the global division
                copyGlobal(idSource, idDest);

                // Link all samples of an instrument to the other instrument (can be the same instrument)
                idSource.typeElement = elementInstSmpl;
                foreach (int i, _sm->getSiblings(idSource))
                {
                    idSource.indexElt2 = i;
                    copy(idSource, idDest);
                }

                newId = idDest;
            }
            break;
        case elementInstSmpl:
            if (idDest.typeElement == elementInst || idDest.typeElement == elementInstSmpl)
                newId = copyLink(idSource, idDest);
            break;
        case elementPrst:
            if (idDest.typeElement == elementPrst || idDest.typeElement == elementPrstInst)
            {
                // Copy the global division
                copyGlobal(idSource, idDest);

                // Link all instruments of a preset to the other preset (can be the same preset)
                idSource.typeElement = elementPrstInst;
                foreach (int i, _sm->getSiblings(idSource))
                {
                    idSource.indexElt2 = i;
                    copy(idSource, idDest);
                }

                newId = idDest;
            }
            break;
        case elementPrstInst:
            if (idDest.typeElement == elementPrst || idDest.typeElement == elementPrstInst)
                newId = copyLink(idSource, idDest);
            break;
        default:
            // Nothing
            break;
        }
    }
    else
    {
        // Copy between two different files
        switch (idSource.typeElement)
        {
        case elementSmpl:
            newId = copySmpl(idSource, idDest);
            break;
        case elementInst:
            newId = copyInst(idSource, idDest, true);
            break;
        case elementPrst:
            newId = copyPrst(idSource, idDest, true);
            break;
        default:
            // Nothing
            break;
        }
    }
    return newId;
}

void Duplicator::setNonInteractive()
{
    _copieSmpl = DUPLIQUER_TOUT;
    _copieInst = DUPLIQUER_TOUT;
    _copiePrst = DUPLIQUER_TOUT;
    _displayWarningGlobal = false;
    _presetFull = true; // Warning already displayed
}

EltID Duplicator::duplicate(EltID idSource)
{
    // Copy within the same soundfont
    EltID duplicatedId;
    switch (idSource.typeElement)
    {
    case elementSmpl:
        _copieSmpl = DUPLIQUER_TOUT;
        duplicatedId = copySmpl(idSource, EltID(elementSf2, idSource.indexSf2));
        break;
    case elementInst:
        _copieInst = DUPLIQUER_TOUT;
        duplicatedId = copyInst(idSource, EltID(elementSf2, idSource.indexSf2), false);
        break;
    case elementInstSmpl:
        duplicatedId = copyLink(idSource, EltID(elementInst, idSource.indexSf2, idSource.indexElt));
        break;
    case elementPrst:
        _copiePrst = DUPLIQUER_TOUT;
        duplicatedId = copyPrst(idSource, EltID(elementSf2, idSource.indexSf2), false);
        break;
    case elementPrstInst:
        duplicatedId = copyLink(idSource, EltID(elementPrst, idSource.indexSf2, idSource.indexElt));
        break;
    default:
        // Nothing
        break;
    }

    return duplicatedId;
}

/////////////////////////////////
// OPERATIONS DANS UN MEME SF2 //
/////////////////////////////////

// Lien d'un sample dans un instrument
// idSource : sample
// idDest   : inst ou instSmpl
EltID Duplicator::linkSmpl(EltID idSource, EltID idDest)
{
    idDest.typeElement = elementInstSmpl;
    idDest.indexElt2 = _sm->add(idDest);
    AttributeValue val;
    val.dwValue = idSource.indexElt;
    _sm->set(idDest, champ_sampleID, val);

    // Balance
    if (_sm->get(idSource, champ_sfSampleType).sfLinkValue == rightSample ||
            _sm->get(idSource, champ_sfSampleType).sfLinkValue == RomRightSample)
    {
        val.shValue = 500;
        _sm->set(idDest, champ_pan, val);
    }
    else if (_sm->get(idSource, champ_sfSampleType).sfLinkValue == leftSample ||
             _sm->get(idSource, champ_sfSampleType).sfLinkValue == RomLeftSample)
    {
        val.shValue = -500;
        _sm->set(idDest, champ_pan, val);
    }
    else
    {
        val.shValue = 0;
        _sm->set(idDest, champ_pan, val);
    }

    return idDest;
}

// Lien d'un instrument dans un preset
// idSource : instrument
// idDest   : prst ou prstInst
EltID Duplicator::linkInst(EltID idSource, EltID idDest)
{
    idDest.typeElement = elementPrstInst;
    idDest.indexElt2 = _sm->add(idDest);
    AttributeValue val;
    val.dwValue = idSource.indexElt;
    _sm->set(idDest, champ_instrument, val);
    return idDest;
}

// Copie d'un instrument lié dans un autre instrument
// idSource : instSmpl ou prstInst
// idDest   : inst/instSmpl ou prst/prstInst (autre élément)
EltID Duplicator::copyLink(EltID idSource, EltID idDest)
{
    idDest.typeElement = idSource.typeElement;
    idDest.indexElt2 = _sm->add(idDest);

    // Copie des gens
    copyGen(idSource, idDest);

    // Copie des mods
    copyMod(idSource, idDest);

    return idDest;
}

// Copie d'une division global d'un instrument ou d'un preset à un autre
// idSource : inst ou prst
// idDest   : inst/instSmpl ou prst/prstInst (autre élément)
void Duplicator::copyGlobal(EltID idSource, EltID idDest)
{
    if (isGlobalEmpty(idSource))
        return;

    if (idSource.typeElement == elementInst)
        idDest.typeElement = elementInst;
    else
        idDest.typeElement = elementPrst;

    if (isGlobalEmpty(idDest))
    {
        // Copie des paramètres et modulateurs globaux
        copyGen(idSource, idDest);
        copyMod(idSource, idDest);
    }
    else if (_displayWarningGlobal)
        warnGlobalNotCopied();
    _displayWarningGlobal = false;
}

//////////////////////////////////
// OPERATIONS DANS UN AUTRE SF2 //
//////////////////////////////////

// Copy  a sample in another sf2
// idSource: sample
// idDest  : a different indexSf2 coming from another file
EltID Duplicator::copySmpl(EltID idSource, EltID idDest)
{
    // Try to find a sample with the same name in the initial elements
    idDest.typeElement = elementSmpl;
    QString nom = _sm->getQstr(idSource, champ_name);
    int index = -1;
    if (_copieSmpl != DUPLIQUER_TOUT)
    {
        foreach (int j, _initialSmplIndexes[idDest.indexSf2])
        {
            idDest.indexElt = j;
            if (_sm->getQstr(idDest, champ_name).compare(limitName(nom, idDest)) == 0)
                index = j;
        }

        // Replacement?
        if (_copieSmpl != REMPLACER_TOUT && _copieSmpl != IGNORER_TOUT && index != -1)
            _copieSmpl = askReplacement(tr("The sample \"%1\" already exists.<br />Replace?").arg(limitName(nom, idDest)));
    }
    if (index != -1 && _copieSmpl != DUPLIQUER_TOUT && _copieSmpl != DUPLIQUER)
    {
        // utilisation de l'index d'un sample existant
        idDest.indexElt = index;
    }
    else
    {
        // Create a new sample
        idDest.indexElt = _sm->add(idDest);
    }

    // Possibly adapt the name
    if (_copieSmpl == DUPLIQUER || _copieSmpl == DUPLIQUER_TOUT)
        nom = adaptName(nom, idDest);

    if (index == -1 || (_copieSmpl != IGNORER && _copieSmpl != IGNORER_TOUT))
    {
        // Sample data, in a container only in an SFe soundfont
        Sound * soundSource = _sm->getSound(idSource);
        Sound * soundDest = _sm->getSound(idDest);
        soundDest->copyDataFrom(soundSource);
        if (_sm->getFormat(idDest.indexSf2) != FORMAT_SFE)
            soundDest->removeContainer();

        // Sample properties
        _sm->set(idDest, champ_dwSampleRate, _sm->get(idSource, champ_dwSampleRate));
        _sm->set(idDest, champ_dwStartLoop, _sm->get(idSource, champ_dwStartLoop));
        _sm->set(idDest, champ_dwEndLoop, _sm->get(idSource, champ_dwEndLoop));
        _sm->set(idDest, champ_sfSampleType, _sm->get(idSource, champ_sfSampleType));
        _sm->set(idDest, champ_byOriginalPitch, _sm->get(idSource, champ_byOriginalPitch));
        _sm->set(idDest, champ_chPitchCorrection, _sm->get(idSource, champ_chPitchCorrection));
        _sm->set(idDest, champ_bpsFile, _sm->get(idSource, champ_bpsFile));
        _sm->set(idDest, champ_name, nom);

        // Link
        if (_sm->get(idSource, champ_sfSampleType).sfLinkValue != RomMonoSample &&
                _sm->get(idSource, champ_sfSampleType).sfLinkValue != monoSample)
        {
            // Possible?
            EltID idSourceLink = idSource;
            idSourceLink.indexElt = _sm->get(idSource, champ_wSampleLink).dwValue;
            AttributeValue val;
            if (_listCopy.contains(idSourceLink))
            {
                // Association
                EltID idDestLink = _listPaste.at(_listCopy.indexOf(idSourceLink));
                val.dwValue = idDestLink.indexElt;
                _sm->set(idDest, champ_wSampleLink, val);
                val.dwValue = idDest.indexElt;
                _sm->set(idDestLink, champ_wSampleLink, val);

                switch (_sm->get(idSource, champ_sfSampleType).sfLinkValue)
                {
                case linkedSample:
                    val.sfLinkValue = linkedSample;
                    break;
                case rightSample:
                    val.sfLinkValue = leftSample;
                    break;
                case leftSample:
                    val.sfLinkValue = rightSample;
                    break;
                case RomLinkedSample:
                    val.sfLinkValue = RomLinkedSample;
                    break;
                case RomRightSample:
                    val.sfLinkValue = RomLeftSample;
                    break;
                case RomLeftSample:
                    val.sfLinkValue = RomRightSample;
                    break;
                default:
                    val.dwValue = 0;
                    _sm->set(idDest, champ_wSampleLink, val);
                    _sm->set(idDestLink, champ_wSampleLink, val);

                    val.sfLinkValue = monoSample;
                    _sm->set(idDest, champ_sfSampleType, val);
                    break;
                }
                _sm->set(idDestLink, champ_sfSampleType, val);
            }
            else
            {
                if (_sm->get(idSource, champ_sfSampleType).sfLinkValue == linkedSample ||
                        _sm->get(idSource, champ_sfSampleType).sfLinkValue == rightSample ||
                        _sm->get(idSource, champ_sfSampleType).sfLinkValue == leftSample)
                    val.sfLinkValue = monoSample;
                else
                    val.sfLinkValue = RomMonoSample;
                _sm->set(idDest, champ_sfSampleType, val);
            }
        }
    }

    // Copy the copied element with its match
    _listCopy << idSource;
    _listPaste << idDest;

    return idDest;
}

// Copie d'un instrument dans un autre sf2
// idSource : instrument
// idDest   : indexSf2 différent ou provenant d'un autre fichier
EltID Duplicator::copyInst(EltID idSource, EltID idDest, bool withSmpl)
{
    if (withSmpl)
    {
        // Copie des samples associés
        EltID idSmpl = idSource;
        idSource.typeElement = elementInstSmpl;
        idSmpl.typeElement = elementSmpl;
        foreach (int i, _sm->getSiblings(idSource))
        {
            idSource.indexElt2 = i;
            idSmpl.indexElt = _sm->get(idSource, champ_sampleID).dwValue;
            if (!_listCopy.contains(idSmpl)) // Ne pas copier un smpl déjà copié
                copy(idSmpl, idDest);

            // Stereo sample?
            SFSampleLink sampleLink = _sm->get(idSmpl, champ_sfSampleType).sfLinkValue;
            if (sampleLink != RomMonoSample && sampleLink != monoSample)
            {
                EltID idSmplLink = idSmpl;
                idSmplLink.indexElt = _sm->get(idSmpl, champ_wSampleLink).dwValue;
                if (!_listCopy.contains(idSmplLink))
                    copy(idSmplLink, idDest);
            }
        }
    }

    // Recherche si un instrument du même nom existe déjà dans les éléments initiaux
    idSource.typeElement = elementInst;
    idDest.typeElement = elementInst;
    QString nom = _sm->getQstr(idSource, champ_name);
    int index = -1;
    if (_copieInst != DUPLIQUER_TOUT)
    {
        foreach (int j, _initialInstIndexes[idDest.indexSf2])
        {
            idDest.indexElt = j;
            if (_sm->getQstr(idDest, champ_name).compare(limitName(nom, idDest)) == 0)
                index = j;
        }

        // Remplacement ?
        if (_copieInst != REMPLACER_TOUT && _copieInst != IGNORER_TOUT && (index != -1))
            _copieInst = askReplacement(tr("The instrument \"%1\" already exists.<br />Replace?").arg(limitName(nom, idDest)));
    }
    if (index != -1 && _copieInst != DUPLIQUER_TOUT && _copieInst != DUPLIQUER)
    {
        // Utilisation de l'index d'un instrument existant
        idDest.indexElt = index;

        // Effacement des mods globaux, gens globaux et des InstSmpl
        if (_copieInst == REMPLACER || _copieInst == REMPLACER_TOUT)
            reset(idDest);
    }
    else
    {
        // Création d'un nouvel instrument
        idDest.indexElt = _sm->add(idDest);
    }

    // Adaptation éventuelle du nom
    if (_copieInst == DUPLIQUER || _copieInst == DUPLIQUER_TOUT)
        nom = adaptName(nom, idDest);

    // Modification de l'instrument
    if (index == -1 || (_copieInst != IGNORER && _copieInst != IGNORER_TOUT))
    {
        // Info
        _sm->set(idDest, champ_name, limitName(nom, idDest));

        // Gen globaux
        copyGen(idSource, idDest);

        // Mod globaux
        copyMod(idSource, idDest);

        // Copie des InstSmpl
        idSource.typeElement = elementInstSmpl;
        idDest.typeElement = elementInstSmpl;
        foreach (int i, _sm->getSiblings(idSource))
        {
            idSource.indexElt2 = i;
            // Création d'un lien avec sample
            idDest.indexElt2 = _sm->add(idDest);

            // Copie des gens
            copyGen(idSource, idDest);

            // Copie des mods
            copyMod(idSource, idDest);
        }
        idSource.typeElement = elementInst;
        idDest.typeElement = elementInst;

        // Parameters and modulators in the format of the destination, then same sound with its default modulators
        SfeConversion(_sm).convertCopy(idDest, idSource.indexSf2);
        compensateDefaultModulators(idSource, idDest);
    }

    // Enregistrement de l'élément copié, avec sa correspondance
    _listCopy << idSource;
    _listPaste << idDest;

    return idDest;
}

// Copie d'un preset dans un autre sf2
// idSource : preset
// idDest   : indexSf2 différent ou provenant d'un autre fichier
EltID Duplicator::copyPrst(EltID idSource, EltID idDest, bool withInst)
{
    if (withInst)
    {
        // Copie des instruments associés
        EltID idInst = idSource;
        idSource.typeElement = elementPrstInst;
        idInst.typeElement = elementInst;
        foreach (int i,_sm->getSiblings(idSource))
        {
            idSource.indexElt2 = i;
            idInst.indexElt = _sm->get(idSource, champ_instrument).dwValue;
            if (!_listCopy.contains(idInst)) // Ne pas copier un inst déjà copié
                copy(idInst, idDest);
        }
    }

    // Recherche si un preset du même nom existe déjà dans les éléments initiaux
    idSource.typeElement = elementPrst;
    idDest.typeElement = elementPrst;
    QString nom = _sm->getQstr(idSource, champ_name);
    int index = -1;
    if (_copiePrst != DUPLIQUER_TOUT)
    {
        foreach (int j, _initialPrstIndexes[idDest.indexSf2])
        {
            idDest.indexElt = j;
            if (_sm->getQstr(idDest, champ_name).compare(limitName(nom, idDest)) == 0)
                index = j;
        }

        // Remplacement ?
        if (_copiePrst != REMPLACER_TOUT && _copiePrst != IGNORER_TOUT && (index != -1))
            _copiePrst = askReplacement(tr("The preset \"%1\" already exists.<br/>Replace?").arg(limitName(nom, idDest)));
    }
    if (index != -1 && _copiePrst != DUPLIQUER_TOUT && _copiePrst != DUPLIQUER)
    {
        // Utilisation de l'index d'un preset existant
        idDest.indexElt = index;

        // Effacement des mods globaux, gens globaux et des PrstInst
        if (_copiePrst == REMPLACER || _copiePrst == REMPLACER_TOUT)
            reset(idDest);
    }
    else
    {
        // Vérification qu'un emplacement dans la banque est disponible
        int numPreset = _sm->get(idSource, champ_wPreset).wValue;
        int numBank = SfeConversion::convertBank(_sm->get(idSource, champ_wBank).wValue, _sm->getFormat(idSource.indexSf2),
                                                 _sm->getFormat(idDest.indexSf2));
        _sm->firstAvailablePresetBank(idDest, numBank, numPreset);
        if (numPreset == -1)
        {
            // Aucun preset disponible
            if (!_presetFull)
            {
                warnNoPresetAvailable();
                _presetFull = true;
            }
            idDest.indexElt = -1;
        }
        else
        {
            // Création d'un nouveau preset
            idDest.indexElt = _sm->add(idDest);
            AttributeValue val;
            val.wValue = numBank;
            _sm->set(idDest, champ_wBank, val);
            val.wValue = numPreset;
            _sm->set(idDest, champ_wPreset, val);
        }
    }

    // Adaptation éventuelle du nom
    if (_copiePrst == DUPLIQUER || _copiePrst == DUPLIQUER_TOUT)
        nom = adaptName(nom, idDest);

    // Modification du preset
    if (idDest.indexElt != -1 && (index == -1 || (_copiePrst != IGNORER && _copiePrst != IGNORER_TOUT)))
    {
        // Info
        _sm->set(idDest, champ_name, limitName(nom, idDest));

        // Gen globaux
        copyGen(idSource, idDest);

        // Mod globaux
        copyMod(idSource, idDest);

        // Copie des PrstInst
        idSource.typeElement = elementPrstInst;
        idDest.typeElement = elementPrstInst;
        foreach (int i, _sm->getSiblings(idSource))
        {
            idSource.indexElt2 = i;

            // Création d'un lien avec instrument
            idDest.indexElt2 = _sm->add(idDest);

            // Copie des gens
            copyGen(idSource, idDest);

            // Copie des mods
            copyMod(idSource, idDest);
        }
        idSource.typeElement = elementPrst;
        idDest.typeElement = elementPrst;
        SfeConversion(_sm).convertCopy(idDest, idSource.indexSf2);
    }

    // Enregistrement de l'élément copié, avec sa correspondance
    _listCopy << idSource;
    _listPaste << idDest;

    return idDest;
}


/////////////////
// UTILITAIRES //
/////////////////

// Copie de tous les gen d'un élément dans un autre
void Duplicator::copyGen(EltID idSource, EltID idDest)
{
    EltID idGen = idSource;
    switch (idSource.typeElement)
    {
    case elementInstSmpl: case elementInstSmplGen:
        if (idDest.typeElement != elementInstSmpl)
            return;
        idGen.typeElement = elementInstSmplGen;
        break;
    case elementInst: case elementInstGen:
        if (idDest.typeElement != elementInst)
            return;
        idGen.typeElement = elementInstGen;
        break;
    case elementPrstInst: case elementPrstInstGen:
        if (idDest.typeElement != elementPrstInst)
            return;
        idGen.typeElement = elementPrstInstGen;
        break;
    case elementPrst: case elementPrstGen:
        if (idDest.typeElement != elementPrst)
            return;
        idGen.typeElement = elementPrstGen;
        break;
    default:
        return;
    }

    AttributeValue val;
    foreach (int i, _sm->getSiblings(idGen))
    {
        // Copie, sauf bank et preset
        if (i == champ_wBank || i == champ_wPreset)
            continue;

        if (i == champ_sampleID || i == champ_instrument)
        {
            // Ajustement des liens
            EltID idLinkSource = idSource;
            if (i == champ_sampleID)
                idLinkSource.typeElement = elementSmpl;
            else
                idLinkSource.typeElement = elementInst;
            idLinkSource.indexElt = _sm->get(idSource, (AttributeType)i).dwValue;
            if (_listCopy.contains(idLinkSource))
                val.dwValue = _listPaste.at(_listCopy.indexOf(idLinkSource)).indexElt;
            else
                val.dwValue = idLinkSource.indexElt;
        }
        else
            val = _sm->get(idSource, (AttributeType)i);
        _sm->set(idDest, (AttributeType)i, val);
    }

    // Generators of an SFe file that are kept but not used
    QString generators = _sm->getQstr(idSource, champ_unusedGenerators);
    if (!generators.isEmpty())
        _sm->set(idDest, champ_unusedGenerators, generators);
}

// Copie de tous les mod d'un élément dans un autre
void Duplicator::copyMod(EltID idSource, EltID idDest)
{
    switch (idSource.typeElement)
    {
    case elementInstSmpl: case elementInstSmplMod:
        if (idDest.typeElement == elementInstSmpl || idDest.typeElement == elementInstSmplMod)
            idDest.typeElement = elementInstSmplMod;
        else
            return;
        idSource.typeElement = elementInstSmplMod;
        break;
    case elementInst: case elementInstMod:
        if (idDest.typeElement == elementInst || idDest.typeElement == elementInstMod)
            idDest.typeElement = elementInstMod;
        else
            return;
        idSource.typeElement = elementInstMod;
        break;
    case elementPrstInst: case elementPrstInstMod:
        if (idDest.typeElement == elementPrstInst || idDest.typeElement == elementPrstInstMod)
            idDest.typeElement = elementPrstInstMod;
        else
            return;
        idSource.typeElement = elementPrstInstMod;
        break;
    case elementPrst: case elementPrstMod:
        if (idDest.typeElement == elementPrst || idDest.typeElement == elementPrstMod)
            idDest.typeElement = elementPrstMod;
        else
            return;
        idSource.typeElement = elementPrstMod;
        break;
    case elementSf2: case elementSf2Mod:
        if (idDest.typeElement == elementSf2 || idDest.typeElement == elementSf2Mod)
            idDest.typeElement = elementSf2Mod;
        else
            return;
        idSource.typeElement = elementSf2Mod;
        break;
    default:
        return;
    }

    _sm->copyModulators(idSource, idDest);
}

void Duplicator::copyDefaultModulators(int sf2Source, int sf2Dest)
{
    // Another format: list converted
    const SoundfontFormat format = _sm->getFormat(sf2Dest);
    if ((_sm->getFormat(sf2Source) == FORMAT_SFE) != (format == FORMAT_SFE))
    {
        SfeConversion conversion(_sm);
        conversion.setDefaultModulators(sf2Dest, conversion.getDefaultModulators(sf2Source, format));
        return;
    }

    // Back to the default modulators of the sf2 format, then possibly the same list as the source
    _sm->customizeDefaultModulators(sf2Dest, false);
    if (_sm->get(EltID(elementSf2, sf2Source), champ_customDefaultMods).wValue == 0)
        return;
    _sm->customizeDefaultModulators(sf2Dest, true);
    EltID idMod(elementSf2Mod, sf2Dest);
    foreach (int i, _sm->getSiblings(idMod))
    {
        idMod.indexMod = i;
        _sm->remove(idMod);
    }
    copyMod(EltID(elementSf2, sf2Source), EltID(elementSf2, sf2Dest));
}

void Duplicator::compensateDefaultModulators(EltID idSource, EltID idDest)
{
    if (idSource.indexSf2 == idDest.indexSf2)
        return;

    // Modulators added to the global division so that the instrument sounds the same with the default modulators of
    // the destination
    idDest.typeElement = elementInstMod;
    QList<ModulatorData> globalModulators;
    foreach (int i, _sm->getSiblings(idDest))
    {
        idDest.indexMod = i;
        globalModulators << _sm->getModulator(idDest);
    }
    QList<ModulatorData> sourceModulators = SfeConversion(_sm).getDefaultModulators(idSource.indexSf2, _sm->getFormat(idDest.indexSf2));
    if (_sm->getFormat(idSource.indexSf2) == FORMAT_SFE && _sm->getFormat(idDest.indexSf2) == FORMAT_SFE)
        for (ModulatorData &modulator : sourceModulators)
            _sm->copyCurves(idSource.indexSf2, idDest.indexSf2, modulator);
    QList<ModulatorData> modulators = SoundfontManager::getDefaultModulatorCompensation(
        sourceModulators, _sm->getDefaultModulators(idDest.indexSf2), globalModulators);
    foreach (const ModulatorData &modulator, modulators)
        _sm->addModulator(idDest, modulator);
}

// Réinitialisation d'un instrument ou preset
void Duplicator::reset(EltID idDest)
{
    // Suppression des paramètres
    EltID id = idDest;
    if (idDest.typeElement == elementInst)
        id.typeElement = elementInstGen;
    else
        id.typeElement = elementPrstGen;
    QList<int> paramTypes = _sm->getSiblings(id);
    foreach (int paramType, paramTypes)
    {
        id.indexMod = paramType;
        if (paramType != champ_wBank && paramType != champ_wPreset) // On garde bank et preset
            _sm->reset(id, (AttributeType)paramType);
    }

    // Suppression des modulateurs
    if (idDest.typeElement == elementInst)
        id.typeElement = elementInstMod;
    else
        id.typeElement = elementPrstMod;
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexMod = i;
        _sm->remove(id);
    }

    // Suppression des éléments liés
    if (idDest.typeElement == elementInst)
        id.typeElement = elementInstSmpl;
    else
        id.typeElement = elementPrstInst;
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt2 = i;
        _sm->remove(id);
    }
}

bool Duplicator::isGlobalEmpty(EltID id)
{
    // Nombre de paramètres présents
    if (id.typeElement == elementInst || id.typeElement == elementInstSmpl)
        id.typeElement = elementInstGen;
    else
        id.typeElement = elementPrstGen;
    bool isEmpty = _sm->getSiblings(id).empty();

    // Nombre de modulateurs
    if (id.typeElement == elementInstGen)
        id.typeElement = elementInstMod;
    else
        id.typeElement = elementPrstMod;
    isEmpty = isEmpty && _sm->getSiblings(id).empty();

    return isEmpty;
}

QString Duplicator::limitName(QString name, EltID idDest)
{
    return _sm->getSoundfonts()->getSoundfont(idDest.indexSf2)->limitName(name);
}

QString Duplicator::adaptName(QString name, EltID idDest)
{
    const int maxLength = _sm->getFormat(idDest.indexSf2) == FORMAT_SFE ? 40 : 20;

    // List of all existing names
    QStringList listName;
    QList<int> nbElt;
    if (idDest.typeElement == elementSmpl)
        nbElt = _initialSmplIndexes[idDest.indexSf2];
    else if (idDest.typeElement == elementInst)
        nbElt = _initialInstIndexes[idDest.indexSf2];
    else if (idDest.typeElement == elementPrst)
        nbElt = _initialPrstIndexes[idDest.indexSf2];
    foreach (int j, nbElt)
    {
        idDest.indexElt = j;
        listName << _sm->getQstr(idDest, champ_name);
    }

    // If the name ends with a suffix such as "-1", possibly remove it
    QRegularExpression regEx("-[0-9]+$");
    int suffixPos = name.indexOf(regEx);
    if (suffixPos >= 0)
    {
        // The name without the suffix must exist
        QString tmp = name.left(suffixPos);
        if (listName.contains(tmp))
            name = tmp;
    }

    int suffixNumber = 0;
    while (listName.contains(getName(name, maxLength, suffixNumber), Qt::CaseInsensitive) && suffixNumber < 100)
    {
        suffixNumber++;
    }
    name = getName(name, maxLength, suffixNumber);

    return name;
}

QString Duplicator::getName(QString name, int maxCharacters, int suffixNumber)
{
    if (suffixNumber == 0)
        return name.left(maxCharacters);
    QString suffix = QString::number(suffixNumber);
    int suffixSize = suffix.length();
    if (suffixSize > 3 || maxCharacters < suffixSize + 1)
        return name.left(maxCharacters);
    return name.left(maxCharacters - suffixSize - 1) + "-" + suffix;
}
