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
#include "sfeconversion.h"
#include <QHash>
#include <QSet>
#include "division.h"
#include "sfe/outputsfe.h"
#include "sferules.h"
#include "soundfontmanager.h"
#include "soundfont.h"
#include "soundfonts.h"
#include "instprst.h"

// Longest silence replacing a sample that cannot be read (10 minutes at 48 kHz): its length can be anything in the file
static const quint32 MAX_SILENCE = 28800000;

SfeConversion::SfeConversion(SoundfontManager * sm) :
    _sm(sm),
    _sf2Index(-1)
{
    this->resetLosses();
}

/// Access to the soundfont

QList<EltID> SfeConversion::getDivisions(EltID idElement)
{
    QList<EltID> divisions;
    divisions << idElement;
    EltID idDivision(idElement.typeElement == elementPrst ? elementPrstInst : elementInstSmpl, idElement.indexSf2, idElement.indexElt);
    foreach (int i, _sm->getSiblings(idDivision))
    {
        idDivision.indexElt2 = i;
        divisions << idDivision;
    }
    return divisions;
}

EltID SfeConversion::getModulatorId(EltID idDivision)
{
    switch (idDivision.typeElement)
    {
    case elementSf2: idDivision.typeElement = elementSf2Mod; break;
    case elementInst: idDivision.typeElement = elementInstMod; break;
    case elementInstSmpl: idDivision.typeElement = elementInstSmplMod; break;
    case elementPrst: idDivision.typeElement = elementPrstMod; break;
    default: idDivision.typeElement = elementPrstInstMod; break;
    }
    return idDivision;
}

EltID SfeConversion::getGeneratorId(EltID idDivision)
{
    switch (idDivision.typeElement)
    {
    case elementInst: idDivision.typeElement = elementInstGen; break;
    case elementInstSmpl: idDivision.typeElement = elementInstSmplGen; break;
    case elementPrst: idDivision.typeElement = elementPrstGen; break;
    default: idDivision.typeElement = elementPrstInstGen; break;
    }
    return idDivision;
}

QList<ModulatorData> SfeConversion::getModulators(EltID idMod)
{
    QList<ModulatorData> modulators;
    foreach (int i, _sm->getSiblings(idMod))
    {
        idMod.indexMod = i;
        modulators << _sm->getModulator(idMod);
    }
    return modulators;
}

QList<ModulatorData> SfeConversion::getResult(const ModulatorConversion &conversion)
{
    QList<ModulatorData> modulators;
    for (int i = 0; i < conversion.converted.count(); i++)
        if (!conversion.isRemoved[i])
            modulators << conversion.converted[i];
    return modulators + conversion.added;
}

static bool isLink(const SFModulator &source)
{
    return !source.CC && source.Index == GC_link;
}

static void removeUnusedLinks(const QList<ModulatorData> &modulators, QList<bool> &isRemoved)
{
    // The modulators that never reach a parameter through their links are removed, then the links that receive nothing
    auto getTarget = [&](int position) {
        for (int i = 0; i < modulators.count(); i++)
            if (modulators[i].index == modulators[position].destOper - 32768)
                return !isRemoved[i] && isLink(modulators[i].srcOper) ? i : -1;
        return -1;
    };
    bool isChanged;
    do {
        isChanged = false;
        for (int i = 0; i < modulators.count(); i++)
        {
            if (isRemoved[i])
                continue;
            int current = i;
            for (int count = 0; current >= 0 && modulators[current].destOper >= 32768; count++)
                current = count < modulators.count() ? getTarget(current) : -1; // Cycle if there are too many links
            bool isUsed = (current >= 0);
            if (isUsed && isLink(modulators[i].srcOper))
            {
                isUsed = false;
                for (int j = 0; j < modulators.count() && !isUsed; j++)
                    isUsed = !isRemoved[j] && modulators[j].destOper == 32768 + modulators[i].index;
            }
            if (!isUsed)
                isRemoved[i] = isChanged = true;
        }
    } while (isChanged);
}

void SfeConversion::set(EltID id, AttributeType champ, qint16 value)
{
    AttributeValue attribute;
    attribute.shValue = value;
    _sm->set(id, champ, attribute);
}

void SfeConversion::applyConversion(EltID idMod, const QList<ModulatorData> &modulators, const ModulatorConversion &conversion)
{
    for (int i = 0; i < modulators.count(); i++)
    {
        idMod.indexMod = modulators[i].index;
        if (conversion.isRemoved[i])
        {
            _sm->remove(idMod);
            continue;
        }
        const ModulatorData &modulator = conversion.converted[i];
        if (modulator.amount != modulators[i].amount)
            this->set(idMod, champ_modAmount, modulator.amount);
        if (!(modulator.amtSrcOper == modulators[i].amtSrcOper))
        {
            AttributeValue value;
            value.sfModValue = modulator.amtSrcOper;
            _sm->set(idMod, champ_sfModAmtSrcOper, value);
        }
        _sm->setModulatorExtension(idMod, modulator.extension);
    }
    idMod.indexMod = -1;
    for (const ModulatorData &modulator : conversion.added)
        _sm->addModulator(idMod, modulator);
}

void SfeConversion::setDefaultModulators(int sf2Index, const QList<ModulatorData> &modulators)
{
    // The list is not read by the synth while it changes
    EltID id(elementSf2, sf2Index);
    _sm->customizeDefaultModulators(sf2Index, false);
    EltID idMod(elementSf2Mod, sf2Index);
    QMap<int, int> newIndexes; // Of the modulators that can be the target of a link
    QList<int> linkedModulators;
    for (const ModulatorData &modulator : modulators)
    {
        const int newIndex = _sm->addModulator(idMod, modulator);
        if (isLink(modulator.srcOper))
            newIndexes[modulator.index] = newIndex;
        if (modulator.destOper >= 32768)
            linkedModulators << newIndex;
    }

    // Adapt the links
    AttributeValue value;
    for (int newIndex : linkedModulators)
    {
        idMod.indexMod = newIndex;
        const int target = _sm->get(idMod, champ_sfModDestOper).wValue - 32768;
        if (newIndexes.contains(target))
        {
            value.wValue = static_cast<quint16>(32768 + newIndexes[target]);
            _sm->set(idMod, champ_sfModDestOper, value);
        }
        else
            _sm->disconnectModulator(idMod);
    }

    value.wValue = 1;
    _sm->set(id, champ_customDefaultMods, value);
}

QList<ModulatorData> SfeConversion::getDefaultModulators(int sf2Index, SoundfontFormat format)
{
    const QList<ModulatorData> modulators = _sm->getDefaultModulators(sf2Index);
    const bool isSfe = (_sm->getFormat(sf2Index) == FORMAT_SFE);
    if (isSfe == (format == FORMAT_SFE))
        return modulators;
    return getResult(isSfe ? convertModulatorsFromSfe(modulators, false, QList<ModulatorData>(), _sm->getSoundfonts()->getSoundfont(sf2Index)->getCurves()) :
                             convertModulatorsToSfe(modulators, QList<ModulatorData>(), false));
}

quint16 SfeConversion::convertBank(quint16 bank, SoundfontFormat sourceFormat, SoundfontFormat destFormat)
{
    return sourceFormat == FORMAT_SFE && destFormat != FORMAT_SFE && isDrumBank(bank, FORMAT_SFE) ? 128 : bank;
}

void SfeConversion::convertCopy(EltID idElement, int sourceIndex)
{
    this->resetLosses();
    _sf2Index = idElement.indexSf2;
    const bool isPreset = (idElement.typeElement == elementPrst);
    const bool isFromSfe = (_sm->getFormat(sourceIndex) == FORMAT_SFE);
    if (isFromSfe == (_sm->getFormat(_sf2Index) == FORMAT_SFE))
        return;
    if (isFromSfe)
    {
        this->removeIgnoredDivisions(idElement, QSet<int>());
        this->convertElementFromSfe(idElement, isPreset ? QList<ModulatorData>() : _sm->getDefaultModulators(sourceIndex),
                                    _sm->getSoundfonts()->getSoundfont(sourceIndex)->getCurves());
    }
    else
        this->convertElementToSfe(idElement, this->getDefaultModulators(sourceIndex, FORMAT_SFE), false, false);
}

void SfeConversion::addSampleLoss(QString text, const QStringList &names)
{
    if (!names.isEmpty())
        addLoss(text.arg(names.join(", ")));
}

/// Modulation wheel

bool SfeConversion::isVibrato(const ModulatorData &modulator, bool isSfe)
{
    return modulator.srcOper.CC && modulator.srcOper.Index == 1 && modulator.srcOper.Type <= typeSwitch &&
           (modulator.destOper == champ_vibLfoToPitch || modulator.destOper == champ_modLfoToPitch) &&
           modulator.amtSrcOper == (isSfe ? SFModulator(GC_modulationDepthRange, typeLinear, false, false) : SFModulator());
}

ModulatorData SfeConversion::toSfeVibrato(ModulatorData modulator)
{
    // The modulation depth range is 50 cents by default, 1 / 32 of its maximum. A larger amount cannot be written.
    if (modulator.amount >= -1023 && modulator.amount <= 1023)
    {
        modulator.amtSrcOper = SFModulator(GC_modulationDepthRange, typeLinear, false, false);
        modulator.amount = static_cast<qint16>(modulator.amount * 32);
    }
    return modulator;
}

int SfeConversion::fromSfeVibrato(int amount)
{
    return qBound(-1023, qRound(amount / 32.0), 1023);
}

bool SfeConversion::isDefaultSend(const ModulatorData &modulator)
{
    return modulator.srcOper.CC && modulator.srcOper.toWord() == (modulator.srcOper.Index | 0x80) &&
           ((modulator.srcOper.Index == 91 && modulator.destOper == champ_reverbEffectsSend) ||
            (modulator.srcOper.Index == 93 && modulator.destOper == champ_chorusEffectsSend)) &&
           modulator.amtSrcOper == SFModulator() && modulator.transOper == SFTransform::linear;
}

QString SfeConversion::getGeneratorName(int generator)
{
    static const char * const NAMES[] = {
        "filterType", "maxFilterFc", "filterQOffset", "vibLfoToFilterFc", "vibLfoToVolume", "modLfoToAmplitude", "vibLfoToAmplitude",
        "fadeModLFO", "fadeVibLFO", "modLfoWaveform", "vibLfoWaveform", "modLfoStartPhase", "vibLfoStartPhase", "modEnv2ToPitch",
        "modEnv2ToFilterFc", "delayModEnv2", "attackModEnv2", "holdModEnv2", "decayModEnv2", "sustainModEnv2", "releaseModEnv2",
        "keyNumToModEnv2Hold", "keyNumToModEnv2Decay", "decay2VolEnv", "sustain2VolEnv", "gain", "delayVoice", "ignoreNoteOff",
        "variationEffectsSend"
    };
    const int index = generator - champ_filterType;
    return index >= 0 && index < static_cast<int>(sizeof(NAMES) / sizeof(NAMES[0])) ? NAMES[index] : QString::number(generator);
}

/// Default modulators of SFe

QList<ModulatorData> SfeConversion::getSfeDefaultModulators(quint32 firstCurve)
{
    const SFModulator none;
    auto create = [](SFModulator source, quint16 destination, qint16 amount, SFModulator amountSource) {
        ModulatorData modulator;
        modulator.srcOper = source;
        modulator.destOper = destination;
        modulator.amount = amount;
        modulator.amtSrcOper = amountSource;
        return modulator;
    };
    auto createWithCurve = [&](quint8 controller, quint16 destination, quint32 curve) {
        ModulatorData modulator = create(SFModulator(controller, typeCustom, false, true), destination, 9600, none);
        modulator.extension.isSet = true;
        modulator.extension.srcCurve = curve;
        return modulator;
    };
    auto cc = [](int number, ModType type, bool descending, bool bipolar) {
        return SFModulator(static_cast<uint8_t>(number), type, descending, bipolar);
    };

    QList<ModulatorData> modulators;
    modulators << create(SFModulator(GC_noteOnVelocity, typeConcave, true, false), champ_initialAttenuation, 960, none)
               << create(cc(1, typeLinear, false, false), champ_vibLfoToPitch, 1600, SFModulator(GC_modulationDepthRange, typeLinear, false, false))
               << create(cc(7, typeConcave, true, false), champ_initialAttenuation, 960, none)
               << create(SFModulator(GC_pitchWheel, typeLinear, false, true), champ_fineTune, 12700,
                         SFModulator(GC_pitchWheelSensitivity, typeLinear, false, false))
               << create(cc(10, typeLinear, false, true), champ_pan, 500, none)
               << create(cc(11, typeConcave, true, false), champ_initialAttenuation, 960, none)
               << create(cc(91, typeLinear, false, false), champ_reverbEffectsSend, 1000, none)
               << create(cc(93, typeLinear, false, false), champ_chorusEffectsSend, 1000, none)
               << createWithCurve(73, champ_attackVolEnv, firstCurve)
               << createWithCurve(75, champ_decayVolEnv, firstCurve + 1)
               << createWithCurve(72, champ_releaseVolEnv, firstCurve + 1)
               << create(cc(74, typeLinear, false, true), champ_initialFilterFc, 4800, none)
               << create(cc(71, typeLinear, false, true), champ_filterQOffset, 250, cc(71, typeSwitch, false, false))
               << create(cc(67, typeSwitch, false, false), champ_initialFilterFc, -1200, none)
               << create(cc(94, typeLinear, false, false), champ_variationEffectsSend, 1000, none);
    return modulators;
}

std::vector<SfeCurve> SfeConversion::getSfeDefaultCurves()
{
    // Value of the controller => output of the curve, for the attack time then for the decay and release times
    typedef std::vector<std::pair<int, uint16_t>> Values;
    const Values attack = { { 0, 0 }, { 64, 8192 }, { 69, 8192 }, { 70, 8260 }, { 72, 8453 }, { 74, 8661 }, { 77, 8988 }, { 81, 9444 },
                            { 87, 10149 }, { 95, 11112 }, { 105, 12337 }, { 119, 14075 }, { 127, 15074 } };
    const Values decay = { { 0, 0 }, { 64, 8192 }, { 65, 8263 }, { 66, 8290 }, { 67, 8297 }, { 110, 8297 }, { 111, 8309 }, { 113, 8387 },
                           { 114, 8434 }, { 115, 8488 }, { 116, 8548 }, { 117, 8618 }, { 118, 8697 }, { 119, 8789 }, { 120, 8896 },
                           { 121, 9023 }, { 122, 9176 }, { 123, 9363 }, { 124, 9601 }, { 125, 9919 }, { 126, 10384 }, { 127, 11205 } };
    std::vector<SfeCurve> curves(2);
    curves[0].name = "Attack time";
    curves[1].name = "Decay and release times";
    for (int i = 0; i < 2; i++)
        for (const std::pair<int, uint16_t> &value : (i == 0 ? attack : decay))
            curves[i].points.push_back({ static_cast<uint16_t>(SfeRules::fromMidi7(value.first)), value.second });
    return curves;
}

/// To SFe

void SfeConversion::convertToSfe(int sf2Index, bool isExtended)
{
    this->resetLosses();
    _sf2Index = sf2Index;
    EltID id(elementSf2, sf2Index);
    if (!_sm->isValid(id) || _sm->getFormat(sf2Index) == FORMAT_SFE)
        return;

    // Default modulators with which the soundfont is played, before changing the format
    const bool hasOwnDefaults = _sm->get(id, champ_customDefaultMods).wValue != 0;
    QList<ModulatorData> newDefaults;
    QString curves;
    if (isExtended && !hasOwnDefaults)
    {
        newDefaults = getSfeDefaultModulators(0);
        curves = Soundfont::curvesToString(getSfeDefaultCurves());
    }
    else
    {
        newDefaults = getResult(convertModulatorsToSfe(_sm->getDefaultModulators(sf2Index), QList<ModulatorData>(), isExtended));
        if (isExtended && !_sm->getDefaultModulators(sf2Index).isEmpty())
        {
            // Controllers of SFe added to the list of the soundfont
            auto hasController = [&newDefaults](std::initializer_list<int> controllers) {
                for (const ModulatorData &modulator : newDefaults)
                    for (int controller : controllers)
                        if (!SfeRules::isModulatorIgnored(modulator, false, std::vector<SfeCurve>()) &&
                            ((modulator.srcOper.CC && modulator.srcOper.Index == controller) ||
                             (modulator.amtSrcOper.CC && modulator.amtSrcOper.Index == controller)))
                            return true;
                return false;
            };
            const bool isTimeMissing = !hasController({ 72, 73, 75 }), isVariationMissing = !hasController({ 94 });
            foreach (const ModulatorData &modulator, getSfeDefaultModulators(0))
                if ((isTimeMissing && modulator.extension.isSet) || (isVariationMissing && modulator.destOper == champ_variationEffectsSend))
                    newDefaults << modulator;
            if (isTimeMissing)
                curves = Soundfont::curvesToString(getSfeDefaultCurves());
        }
    }

    this->set(id, champ_format, FORMAT_SFE);
    SfVersionTag version;
    version.wMajor = 4;
    version.wMinor = 0;
    AttributeValue value;
    value.sfVerValue = version;
    _sm->set(id, champ_IFIL, value);
    this->set(id, champ_extendedLimits, 0);
    this->convertInfoToSfe();
    this->convertSamplesToSfe();

    if (!curves.isEmpty())
        _sm->set(id, champ_curves, curves);
    this->setDefaultModulators(sf2Index, newDefaults);

    // Instruments and presets
    for (ElementType type : { elementInst, elementPrst })
    {
        EltID idElement(type, sf2Index);
        foreach (int i, _sm->getSiblings(idElement))
        {
            idElement.indexElt = i;
            this->convertElementToSfe(idElement, newDefaults, isExtended, hasOwnDefaults);
        }
    }
}

void SfeConversion::convertElementToSfe(EltID idElement, const QList<ModulatorData> &defaultModulators, bool isExtended, bool hasOwnDefaults)
{
    // Modulators of the levels below, the last one applying if some of them are the same
    const bool isPreset = (idElement.typeElement == elementPrst);
    QList<ModulatorData> lowerModulators;
    if (!isPreset)
        lowerModulators = defaultModulators;
    foreach (EltID idDivision, getDivisions(idElement))
    {
        this->convertGeneratorsToSfe(idDivision, isPreset);
        const EltID idMod = getModulatorId(idDivision);
        const QList<ModulatorData> modulators = getModulators(idMod);
        ModulatorConversion conversion = convertModulatorsToSfe(modulators, lowerModulators, isExtended);

        // In an extended conversion, the resonance of a division is not added to the one of the default modulators of SFe
        if (isExtended && !hasOwnDefaults && !isPreset)
        {
            bool hasResonance = false;
            for (const ModulatorData &modulator : modulators)
                hasResonance |= modulator.srcOper.CC && modulator.srcOper.Index == 71 && modulator.destOper == champ_initialFilterQ &&
                                !SfeRules::isModulatorIgnored(modulator, false, std::vector<SfeCurve>());
            if (hasResonance)
            {
                foreach (ModulatorData modulator, getSfeDefaultModulators(0))
                    if (modulator.destOper == champ_filterQOffset)
                    {
                        modulator.amount = 0;
                        conversion.added << modulator;
                    }
            }
        }
        this->applyConversion(idMod, modulators, conversion);
        if (idDivision.typeElement == idElement.typeElement) // Global division
            lowerModulators << getResult(conversion);
    }
}

void SfeConversion::convertInfoToSfe()
{
    EltID id(elementSf2, _sf2Index);
    _sm->set(id, champ_ISNG, QString("SFe 4"));

    // No ROM in this format
    _sm->set(id, champ_IROM, QString());
    AttributeValue value;
    value.dwValue = 0;
    _sm->set(id, champ_IVER, value);

    // Only two forms are allowed for the date
    QString date = _sm->getQstr(id, champ_ICRD);
    QString newDate = OutputSfe::toSfeDate(date);
    if (date != newDate)
    {
        _sm->set(id, champ_ICRD, newDate);
        if (newDate.isEmpty())
            addLoss(tr("creation date that is not understood: %1").arg(date));
    }

    // Names of 40 bytes
    QStringList names;
    for (ElementType type : { elementSmpl, elementInst, elementPrst })
    {
        EltID idElement(type, _sf2Index);
        foreach (int i, _sm->getSiblings(idElement))
        {
            idElement.indexElt = i;
            QString name = _sm->getQstr(idElement, champ_name);
            if (name.toUtf8().size() <= 40)
                continue;
            _sm->set(idElement, champ_name, name); // Limited to the size of the format
            names << name;
        }
    }
    addSampleLoss(tr("names that are too long, shortened: %1"), names);
}

void SfeConversion::convertSamplesToSfe()
{
    QStringList romSamples;
    EltID id(elementSmpl, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt = i;
        Sound * sound = _sm->getSound(id);
        if (sound->isRom())
        {
            romSamples << _sm->getQstr(id, champ_name);
            _sm->setData(id, QVector<float>(qMin(sound->getRomLength(), MAX_SILENCE), 0.0f));
        }
        const SFSampleLink type = _sm->get(id, champ_sfSampleType).sfLinkValue;
        if (type & 0x8000)
        {
            AttributeValue value;
            value.dwValue = 0;
            value.sfLinkValue = static_cast<SFSampleLink>(type & 0x7FFF);
            _sm->set(id, champ_sfSampleType, value);
        }
    }
    addSampleLoss(tr("samples stored in the ROM of a sound card, replaced by silence: %1"), romSamples);
}

void SfeConversion::convertGeneratorsToSfe(EltID idDivision, bool isPreset)
{
    // The attenuation is in the same unit in both formats once it is read (see SfeRules::attenuationFromSfe), with the steps of the SFe files
    if (_sm->isSet(idDivision, champ_initialAttenuation))
    {
        const qint16 attenuation = _sm->get(idDivision, champ_initialAttenuation).shValue;
        const qint16 newAttenuation = SfeRules::attenuationFromSfe(SfeRules::attenuationToSfe(attenuation));
        if (newAttenuation != attenuation)
            this->set(idDivision, champ_initialAttenuation, newAttenuation);
    }

    // Parameters written by SynthFont and Viena in reserved generators: "vibrato LFO to volume" and "always play the sample to the end"
    if (_sm->isSet(idDivision, champ_unused1))
    {
        this->set(idDivision, champ_vibLfoToVolume, _sm->get(idDivision, champ_unused1).shValue);
        _sm->reset(idDivision, champ_unused1);
    }
    if (!isPreset && _sm->isSet(idDivision, champ_unused4))
    {
        this->set(idDivision, champ_ignoreNoteOff, _sm->get(idDivision, champ_unused4).wValue != 0 ? 1 : 0);
        _sm->reset(idDivision, champ_unused4);
    }

    // Generators without effect: kept with the unused ones
    std::vector<Sf2Reader::Zone::Generator> unusedGenerators;
    EltID idGen = getGeneratorId(idDivision);
    foreach (int i, _sm->getSiblings(idGen))
    {
        if (i == champ_sampleID || i == champ_instrument || (SfeRules::isGenerator(i) && !(isPreset && SfeRules::isInstrumentOnly(i))))
            continue;
        const AttributeType champ = static_cast<AttributeType>(i);
        unusedGenerators.push_back({ static_cast<quint16>(i), _sm->get(idDivision, champ).wValue });
        _sm->reset(idDivision, champ);
    }
    if (!unusedGenerators.empty())
        _sm->set(idDivision, champ_unusedGenerators, Division::generatorsToString(unusedGenerators));
}

static bool isSameVibrato(const ModulatorData &modulator1, const ModulatorData &modulator2)
{
    return modulator1.srcOper == modulator2.srcOper && modulator1.destOper == modulator2.destOper && modulator1.transOper == modulator2.transOper;
}

bool SfeConversion::isOnlyInSfe(const ModulatorData &modulator)
{
    return modulator.srcOper.Type > typeSwitch || modulator.amtSrcOper.Type > typeSwitch || (modulator.transOper & 0x8000) != 0 ||
           (modulator.destOper > champ_endOper && modulator.destOper < 32768) ||
           (!modulator.srcOper.CC && modulator.srcOper.Index == GC_modulationDepthRange) ||
           (!modulator.amtSrcOper.CC && modulator.amtSrcOper.Index == GC_modulationDepthRange);
}

SfeConversion::ModulatorConversion SfeConversion::convertModulatorsToSfe(const QList<ModulatorData> &modulators,
                                                                         const QList<ModulatorData> &lowerModulators, bool isExtended)
{
    ModulatorConversion conversion;
    for (int i = 0; i < modulators.count(); i++)
    {
        const ModulatorData &modulator = modulators[i];
        ModulatorData newModulator = modulator;
        newModulator.extension = ModulatorData::Extension();
        bool isRemoved = isOnlyInSfe(modulator);
        if (!isRemoved && isVibrato(modulator, false))
        {
            // Only the last one is used if a modulator is repeated, and this would not be known after the conversion
            for (int j = i + 1; j < modulators.count(); j++)
                isRemoved |= (modulator == modulators[j]);

            // A large amount cannot follow the modulation depth range: a modulator with an amount of 0 then replaces the one of the
            // levels below, or the other way round
            newModulator = toSfeVibrato(newModulator);
            ModulatorData neutral;
            for (const ModulatorData &lower : lowerModulators)
                if ((isVibrato(lower, true) || isVibrato(lower, false)) && isSameVibrato(lower, modulator) && !(lower == newModulator))
                    neutral = lower;
            if (neutral.amount != 0 && !isRemoved)
            {
                neutral.amount = 0;
                conversion.added << neutral;
            }
        }
        else if (isExtended && isDefaultSend(modulator))
            newModulator.amount = toSfeSend(modulator.amount);
        conversion.converted << newModulator;
        conversion.isRemoved << isRemoved;
    }
    return conversion;
}

/// From SFe

void SfeConversion::resetLosses()
{
    _losses.clear();
    _isGainKept = false;
    _lostGenerators.clear();
    _lostModulators = _lostCurves = _alternatingLoops = _ignoredDivisions = _unknownGenerators = 0;
}

void SfeConversion::convertForDls(int sf2Index)
{
    this->resetLosses();
    _sf2Index = sf2Index;
    EltID id(elementSf2, sf2Index);
    if (!_sm->isValid(id) || _sm->getFormat(sf2Index) != FORMAT_SFE)
        return;
    _isGainKept = true;
    this->convertElementsFromSfe();
    this->convertSamplesFromSfe(false);
    this->addElementLosses("dls");
}

void SfeConversion::convertForSfz(int sf2Index)
{
    this->resetLosses();
    _sf2Index = sf2Index;
    EltID id(elementSf2, sf2Index);
    if (_sm->isValid(id) && _sm->getFormat(sf2Index) == FORMAT_SFE)
        this->convertSamplesFromSfe(false);
}

void SfeConversion::convertElementsFromSfe()
{
    const int sf2Index = _sf2Index;
    EltID id(elementSf2, sf2Index);

    this->removeIgnoredDivisions();

    // Instruments and presets, with the default modulators and the curves of the SFe file
    const std::vector<SfeCurve> curves = _sm->getSoundfonts()->getSoundfont(sf2Index)->getCurves();
    const QList<ModulatorData> defaultModulators = _sm->getDefaultModulators(sf2Index);
    for (ElementType type : { elementInst, elementPrst })
    {
        EltID idElement(type, sf2Index);
        foreach (int i, _sm->getSiblings(idElement))
        {
            idElement.indexElt = i;
            this->convertElementFromSfe(idElement, type == elementPrst ? QList<ModulatorData>() : defaultModulators, curves);
        }
    }

    // Default modulators. None are written if they are the ones of the sf2 format.
    if (_sm->get(id, champ_customDefaultMods).wValue != 0)
    {
        const QList<ModulatorData> newDefaults = getResult(convertModulatorsFromSfe(defaultModulators, false, QList<ModulatorData>(), curves));
        int count;
        const ModulatorData * sf2Defaults = ModulatorData::getDefaultModulators(
            _sm->getSoundfonts()->getSoundfont(sf2Index)->getVelToFilterType(), count);
        bool isSame = (newDefaults.count() == count);
        for (int i = 0; i < count && isSame; i++)
        {
            const int position = static_cast<int>(newDefaults.indexOf(sf2Defaults[i]));
            isSame = position >= 0 && newDefaults[position].amount == sf2Defaults[i].amount;
        }
        if (isSame)
            _sm->customizeDefaultModulators(sf2Index, false);
        else
            this->setDefaultModulators(sf2Index, newDefaults);
    }
    if (!curves.empty())
        _sm->set(id, champ_curves, QString());
}

void SfeConversion::convertFromSfe(int sf2Index, bool isSf3)
{
    this->resetLosses();
    _sf2Index = sf2Index;
    EltID id(elementSf2, sf2Index);
    if (!_sm->isValid(id) || _sm->getFormat(sf2Index) != FORMAT_SFE)
        return;
    this->convertElementsFromSfe();
    this->convertSamplesFromSfe(isSf3);
    this->convertPresetsFromSfe();

    // Format, longer names being allowed if some of them need it
    bool hasLongName = false;
    for (ElementType type : { elementSmpl, elementInst, elementPrst })
    {
        EltID idElement(type, sf2Index);
        foreach (int i, _sm->getSiblings(idElement))
        {
            idElement.indexElt = i;
            hasLongName |= _sm->getQstr(idElement, champ_name).size() > 20;
        }
    }
    this->set(id, champ_extendedLimits, hasLongName ? 1 : 0);
    this->set(id, champ_format, isSf3 ? FORMAT_SF3 : FORMAT_SF2);
    SfVersionTag version;
    version.wMajor = isSf3 ? 3 : 2;
    version.wMinor = isSf3 ? 0 : 4;
    AttributeValue value;
    value.sfVerValue = version;
    _sm->set(id, champ_IFIL, value);
    _sm->set(id, champ_ISNG, QString("EMU8000"));

    // Texts shortened by the limits of the format
    bool isTextShortened = false;
    for (AttributeType champ : { champ_name, champ_ICRD, champ_IENG, champ_IPRD, champ_ICOP, champ_ICMT })
    {
        QString text = _sm->getQstr(id, champ);
        _sm->set(id, champ, text);
        isTextShortened |= (_sm->getQstr(id, champ) != text);
    }

    this->addElementLosses(isSf3 ? "sf3" : "sf2");
    if (isTextShortened)
        addLoss(tr("general information longer than 255 characters, shortened"));
}

void SfeConversion::addElementLosses(QString format)
{
    QStringList generators;
    for (QMap<int, int>::const_iterator it = _lostGenerators.constBegin(); it != _lostGenerators.constEnd(); ++it)
        generators << QString("%1 (%2)").arg(getGeneratorName(it.key())).arg(it.value());
    if (!generators.isEmpty())
        addLoss(tr("parameters that do not exist in the %1 format, with their number of divisions: %2").arg(format).arg(generators.join(", ")));
    if (_lostModulators > 0)
        addLoss(tr("modulators using a parameter or a source that does not exist in the %1 format: %2").arg(format).arg(_lostModulators));
    if (_lostCurves > 0)
        addLoss(tr("modulators using a custom curve: %1").arg(_lostCurves));
    if (_alternatingLoops > 0)
        addLoss(tr("alternating loops, replaced by forward loops: %1").arg(_alternatingLoops));
    if (_ignoredDivisions > 0)
        addLoss(tr("divisions that are not played because of an unknown parameter, removed: %1").arg(_ignoredDivisions));
    if (_unknownGenerators > 0)
        addLoss(tr("unknown parameters: %1").arg(_unknownGenerators));
}

void SfeConversion::convertElementFromSfe(EltID idElement, const QList<ModulatorData> &defaultModulators, const std::vector<SfeCurve> &curves)
{
    QList<ModulatorData> inheritedModulators = defaultModulators;
    foreach (EltID idDivision, getDivisions(idElement))
    {
        this->convertGeneratorsFromSfe(idDivision);
        const EltID idMod = getModulatorId(idDivision);
        const QList<ModulatorData> modulators = getModulators(idMod);
        const ModulatorConversion conversion = convertModulatorsFromSfe(modulators, idElement.typeElement == elementPrst, inheritedModulators, curves);
        this->applyConversion(idMod, modulators, conversion);
        if (idDivision.typeElement == idElement.typeElement) // Global division
            inheritedModulators = conversion.active;
    }
}

void SfeConversion::convertSamplesFromSfe(bool isSf3)
{
    QStringList silentSamples, clippedSamples;
    bool has24Bits = false;
    EltID id(elementSmpl, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt = i;
        Sound * sound = _sm->getSound(id);
        if (sound->isSilent())
        {
            silentSamples << _sm->getQstr(id, champ_name);
            _sm->setData(id, QVector<float>(qMin(sound->getUInt32(champ_dwLength), MAX_SILENCE), 0.0f));
            _sm->set(id, champ_dwSampleRate, _sm->get(id, champ_dwSampleRate)); // Not missing anymore
        }
        else if (sound->getScale() > 1.0f && !(isSf3 && sound->isVorbis()))
        {
            // The compression of a loud sound can exceed the maximum a little: nothing to say under 1 dB
            if (sound->getScale() > 1.122f)
                clippedSamples << _sm->getQstr(id, champ_name);
            _sm->setData(id, sound->getDataFloat(false));
        }
        has24Bits |= sound->getResolution() > 16;
    }
    this->set(EltID(elementSf2, _sf2Index), champ_wBpsSave, has24Bits && !isSf3 ? 24 : 16);
    addSampleLoss(tr("samples that cannot be read, replaced by silence: %1"), silentSamples);
    addSampleLoss(tr("samples whose level exceeds the maximum, clipped: %1"), clippedSamples);
}

void SfeConversion::convertPresetsFromSfe()
{
    // The drums have one bank, 128. The other presets keep their numbers.
    QStringList drums, duplicates;
    QSet<int> numbers;
    EltID id(elementPrst, _sf2Index);
    foreach (int i, _sm->getSiblings(id))
    {
        id.indexElt = i;
        const quint16 bank = _sm->get(id, champ_wBank).wValue;
        quint16 newBank = bank & 0x7FFF;
        if (isDrumBank(bank, FORMAT_SFE))
        {
            newBank = 128;
            if ((bank & 0x7FFF) != 128)
                drums << _sm->getQstr(id, champ_name);
        }
        if (newBank != bank)
            this->set(id, champ_wBank, static_cast<qint16>(newBank));
        const int number = (static_cast<int>(newBank) << 16) | _sm->get(id, champ_wPreset).wValue;
        if (numbers.contains(number))
            duplicates << _sm->getQstr(id, champ_name);
        numbers.insert(number);
    }
    addSampleLoss(tr("drum presets whose bank becomes 128: %1"), drums);
    addSampleLoss(tr("presets having the same numbers as another one: %1"), duplicates);
}

void SfeConversion::removeIgnoredDivisions()
{
    // An instrument without any division left is removed too, with the divisions of the presets using it, then the presets
    QStringList names;
    QSet<int> removedInstruments;
    for (ElementType type : { elementInst, elementPrst })
    {
        EltID idElement(type, _sf2Index);
        QList<EltID> removedElements;
        foreach (int i, _sm->getSiblings(idElement))
        {
            idElement.indexElt = i;
            if (!this->removeIgnoredDivisions(idElement, removedInstruments))
                continue;
            removedElements << idElement;
            names << _sm->getQstr(idElement, champ_name);
        }
        for (const EltID &id : removedElements)
        {
            if (type == elementInst)
                removedInstruments << id.indexElt;
            else
                _sm->remove(id);
        }
    }

    // Not used anymore
    foreach (int i, removedInstruments)
        _sm->remove(EltID(elementInst, _sf2Index, i));
    addSampleLoss(tr("instruments and presets without any division left, removed: %1"), names);
}

bool SfeConversion::removeIgnoredDivisions(EltID idElement, const QSet<int> &removedInstruments)
{
    bool isRemoved = false;
    Soundfont * soundfont = _sm->getSoundfonts()->getSoundfont(_sf2Index);
    InstPrst * element = idElement.typeElement == elementPrst ? soundfont->getPreset(idElement.indexElt) : soundfont->getInstrument(idElement.indexElt);
    EltID idDivision(idElement.typeElement == elementPrst ? elementPrstInst : elementInstSmpl, _sf2Index, idElement.indexElt);
    foreach (int i, _sm->getSiblings(idDivision))
    {
        idDivision.indexElt2 = i;
        const bool isIgnored = element->getDivision(i)->isIgnored();
        if (!isIgnored && (idElement.typeElement == elementInst || !removedInstruments.contains(_sm->get(idDivision, champ_instrument).dwValue)))
            continue;
        _sm->remove(idDivision);
        _ignoredDivisions += isIgnored;
        isRemoved = true;
    }
    return isRemoved && _sm->getSiblings(idDivision).isEmpty();
}

void SfeConversion::convertGeneratorsFromSfe(EltID idDivision)
{
    // Parameters that do not exist
    EltID idGen = getGeneratorId(idDivision);
    foreach (int i, _sm->getSiblings(idGen))
    {
        if (i <= champ_endOper || (i == champ_gain && _isGainKept))
            continue;
        _sm->reset(idDivision, static_cast<AttributeType>(i));
        _lostGenerators[i]++;
    }

    // Loops
    if (_sm->isSet(idDivision, champ_sampleModes))
    {
        const quint16 mode = _sm->get(idDivision, champ_sampleModes).wValue;
        if (mode == 4)
            _alternatingLoops++;
        if (mode > 3)
            this->set(idDivision, champ_sampleModes, mode == 4 ? 1 : 0);
    }

    // Generators without effect: the ones of the sf2 format are kept
    const QString unusedGenerators = _sm->getQstr(idDivision, champ_unusedGenerators);
    if (unusedGenerators.isEmpty())
        return;
    foreach (QString text, unusedGenerators.split(" "))
    {
        const QStringList values = text.split(":");
        const quint16 number = values[0].toUShort();
        if (number < champ_endOper && number != champ_instrument && number != champ_sampleID && values.count() == 2)
        {
            if (!_sm->isSet(idDivision, static_cast<AttributeType>(number)))
                this->set(idDivision, static_cast<AttributeType>(number), static_cast<qint16>(values[1].toUShort()));
        }
        else
            _unknownGenerators++;
    }
    _sm->set(idDivision, champ_unusedGenerators, QString());
}

SfeConversion::ModulatorConversion SfeConversion::convertModulatorsFromSfe(const QList<ModulatorData> &modulators, bool isPreset,
                                                                           const QList<ModulatorData> &inheritedModulators,
                                                                           const std::vector<SfeCurve> &curves)
{
    auto isIdentical = [&curves](const ModulatorData &modulator1, const ModulatorData &modulator2) {
        const uint32_t curves1[2] = { modulator1.extension.srcCurve, modulator1.extension.amtSrcCurve };
        const uint32_t curves2[2] = { modulator2.extension.srcCurve, modulator2.extension.amtSrcCurve };
        return SfeRules::areModulatorsIdentical(modulator1, curves1, modulator2, curves2, curves);
    };

    // Modulators that apply, with the ones of the levels below that are not replaced. The others have no effect: they are removed and
    // nothing is lost.
    ModulatorConversion conversion;
    for (const ModulatorData &modulator : modulators)
        conversion.isRemoved << SfeRules::isModulatorIgnored(modulator, isPreset, curves);
    removeUnusedLinks(modulators, conversion.isRemoved);
    for (int i = 0; i < modulators.count(); i++)
        for (int j = i + 1; j < modulators.count() && !conversion.isRemoved[i]; j++)
            conversion.isRemoved[i] = !conversion.isRemoved[j] && isIdentical(modulators[i], modulators[j]);
    removeUnusedLinks(modulators, conversion.isRemoved);

    conversion.active = inheritedModulators;
    for (int i = 0; i < modulators.count(); i++)
    {
        const ModulatorData &modulator = modulators[i];
        if (conversion.isRemoved[i])
            continue;
        for (int j = static_cast<int>(conversion.active.count()) - 1; j >= 0; j--)
            if (isIdentical(modulator, conversion.active[j]))
                conversion.active.removeAt(j);
        conversion.active << modulator;
    }

    QList<ModulatorData> vibratos; // Already converted
    for (int i = 0; i < modulators.count(); i++)
    {
        const ModulatorData &modulator = modulators[i];
        ModulatorData newModulator = modulator;
        newModulator.extension = ModulatorData::Extension();
        if (conversion.isRemoved[i])
            ;
        else if (modulator.srcOper.Type == typeCustom || modulator.amtSrcOper.Type == typeCustom)
        {
            conversion.isRemoved[i] = true;
            _lostCurves += (modulator.amount != 0);
        }
        else if (isVibrato(modulator, true) || isVibrato(modulator, false))
        {
            // In the sf2 format, this is the same modulator whether it follows the modulation depth range or not: the amounts are
            // added, including the ones of the levels below, that are replaced
            for (const ModulatorData &other : vibratos)
                conversion.isRemoved[i] = conversion.isRemoved[i] || isSameVibrato(other, modulator);
            int amount = 0;
            for (const ModulatorData &other : conversion.active)
                if (isSameVibrato(other, modulator) && (isVibrato(other, true) || isVibrato(other, false)))
                    amount += isVibrato(other, true) ? fromSfeVibrato(other.amount) : other.amount;
            newModulator.amtSrcOper = SFModulator();
            newModulator.amount = static_cast<qint16>(qBound(-32768, amount, 32767));
            vibratos << modulator;
        }
        else if (isOnlyInSfe(modulator))
        {
            conversion.isRemoved[i] = true;
            _lostModulators += (modulator.amount != 0);
        }
        conversion.converted << newModulator;
    }

    // Chains having lost a modulator
    removeUnusedLinks(modulators, conversion.isRemoved);
    return conversion;
}
