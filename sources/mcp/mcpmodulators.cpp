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

#include "mcpmodulators.h"
#include "mcpattributes.h"
#include "mcputils.h"
#include "mcpfunction.h"
#include "soundfontmanager.h"
#include "soundfonts.h"
#include "soundfont.h"
#include <QRegularExpression>

const char * McpModulators::FORMAT =
    "A modulator is {\"source\", \"amount_source\", \"destination\", \"amount\", \"transform\"}. "
    "Sources are \"none\", \"velocity\", \"key\", \"poly_pressure\", \"channel_pressure\", \"pitch_wheel\", "
    "\"pitch_wheel_sensitivity\", \"link\" (output of another modulator) or \"ccN\" (MIDI controller N, for instance "
    "\"cc1\" for the modulation wheel), either as a string or as an object {\"controller\", \"shape\" (linear, concave, "
    "convex, switch), \"polarity\" (unipolar, bipolar), \"direction\" (increasing, decreasing)}. The destination is a "
    "parameter name (see list_parameters) or \"modN\" to feed the modulator N of the same element, whose source then "
    "becomes \"link\". The amount is an "
    "integer in the native soundfont unit of the destination (cents for pitch and filter cutoff, centibels for "
    "attenuation, timecents for durations, 0.1% for pan, sends and sustain levels). The transform is \"linear\" or "
    "\"absolute\". In the SFe format, the source \"modulation_depth_range\" and the shape \"custom\", with the number of a \"curve\" of "
    "the soundfont, are also allowed.";

EltID McpModulators::getModId(EltID idParent, int indexMod)
{
    EltID idMod = idParent;
    switch (idParent.typeElement)
    {
    case elementInst: idMod.typeElement = elementInstMod; break;
    case elementPrst: idMod.typeElement = elementPrstMod; break;
    case elementInstSmpl: idMod.typeElement = elementInstSmplMod; break;
    case elementPrstInst: idMod.typeElement = elementPrstInstMod; break;
    case elementSf2:
        if (SoundfontManager::getInstance()->get(idParent, champ_customDefaultMods).wValue == 0)
            throw McpException("the soundfont uses the default modulators of the sf2 specification: give it its own list "
                               "first (set_default_modulators)");
        idMod.typeElement = elementSf2Mod;
        break;
    default:
        throw McpException("modulators belong to instruments, presets, divisions or soundfonts (default modulators)");
    }
    idMod.indexMod = indexMod;
    return idMod;
}

QJsonArray McpModulators::getAll(EltID idParent)
{
    EltID idMod = getModId(idParent, -1);
    QJsonArray result;
    foreach (int i, SoundfontManager::getInstance()->getSiblings(idMod))
    {
        idMod.indexMod = i;
        result.append(toJson(idMod));
    }
    return result;
}

QJsonValue McpModulators::sourceToJson(SFModulator source, quint32 curve)
{
    QString controller;
    if (source.CC)
        controller = QString("cc%1").arg(source.Index);
    else
    {
        switch (source.Index)
        {
        case GC_noController: controller = "none"; break;
        case GC_noteOnVelocity: controller = "velocity"; break;
        case GC_noteOnKeyNumber: controller = "key"; break;
        case GC_polypressure: controller = "poly_pressure"; break;
        case GC_channelPressure: controller = "channel_pressure"; break;
        case GC_pitchWheel: controller = "pitch_wheel"; break;
        case GC_pitchWheelSensitivity: controller = "pitch_wheel_sensitivity"; break;
        case GC_modulationDepthRange: controller = "modulation_depth_range"; break;
        case GC_link: controller = "link"; break;
        default: controller = QString("general_%1").arg(source.Index); break;
        }
    }
    if (controller == "none")
        return controller;

    static const char * shapes[4] = { "linear", "concave", "convex", "switch" };
    QJsonObject result;
    result["controller"] = controller;
    result["shape"] = source.Type < 4 ? shapes[source.Type] : (source.Type == typeCustom ? "custom" : "unknown");
    if (source.Type == typeCustom)
        result["curve"] = static_cast<double>(curve);
    result["polarity"] = source.isBipolar ? "bipolar" : "unipolar";
    result["direction"] = source.isDescending ? "decreasing" : "increasing";
    return result;
}

SFModulator McpModulators::readSource(QJsonValue value, QString fieldName)
{
    QJsonObject object;
    if (value.isString())
        object["controller"] = value.toString();
    else if (value.isObject())
        object = value.toObject();
    else
        throw McpException("\"" + fieldName + "\" must be a controller name or an object");

    SFModulator source;
    QString controller = object.value("controller").toString("none").trimmed().toLower();
    static QRegularExpression ccRegex("^cc(\\d+)$");
    QRegularExpressionMatch match = ccRegex.match(controller);
    if (match.hasMatch())
    {
        int number = match.captured(1).toInt();
        if (number > 127)
            throw McpException("\"" + fieldName + "\": controller number must be between 0 and 127");
        source.CC = true;
        source.Index = static_cast<uint8_t>(number);
    }
    else
    {
        source.CC = false;
        if (controller == "none") source.Index = GC_noController;
        else if (controller == "velocity") source.Index = GC_noteOnVelocity;
        else if (controller == "key") source.Index = GC_noteOnKeyNumber;
        else if (controller == "poly_pressure") source.Index = GC_polypressure;
        else if (controller == "channel_pressure") source.Index = GC_channelPressure;
        else if (controller == "pitch_wheel") source.Index = GC_pitchWheel;
        else if (controller == "pitch_wheel_sensitivity") source.Index = GC_pitchWheelSensitivity;
        else if (controller == "modulation_depth_range") source.Index = GC_modulationDepthRange;
        else if (controller == "link") source.Index = GC_link;
        else
            throw McpException("\"" + fieldName + "\": unknown controller \"" + controller + "\"");
    }

    QString shape = object.value("shape").toString("linear");
    if (shape == "linear") source.Type = typeLinear;
    else if (shape == "concave") source.Type = typeConcave;
    else if (shape == "convex") source.Type = typeConvex;
    else if (shape == "switch") source.Type = typeSwitch;
    else if (shape == "custom") source.Type = typeCustom;
    else
        throw McpException("\"" + fieldName + "\": unknown shape \"" + shape + "\"");

    QString polarity = object.value("polarity").toString("unipolar");
    if (polarity != "unipolar" && polarity != "bipolar")
        throw McpException("\"" + fieldName + "\": polarity must be \"unipolar\" or \"bipolar\"");
    source.isBipolar = (polarity == "bipolar");

    QString direction = object.value("direction").toString("increasing");
    if (direction != "increasing" && direction != "decreasing")
        throw McpException("\"" + fieldName + "\": direction must be \"increasing\" or \"decreasing\"");
    source.isDescending = (direction == "decreasing");
    return source;
}

QString McpModulators::nativeUnit(AttributeType champ)
{
    switch (champ)
    {
    case champ_initialAttenuation: case champ_sustainVolEnv: case champ_modLfoToVolume: case champ_initialFilterQ:
    case champ_filterQOffset: case champ_vibLfoToVolume: case champ_sustain2VolEnv: case champ_gain:
        return "centibels";
    case champ_pan: case champ_chorusEffectsSend: case champ_reverbEffectsSend: case champ_sustainModEnv:
    case champ_sustainModEnv2: case champ_modLfoToAmplitude: case champ_vibLfoToAmplitude: case champ_variationEffectsSend:
        return "0.1%";
    case champ_delayModEnv: case champ_attackModEnv: case champ_holdModEnv: case champ_decayModEnv:
    case champ_releaseModEnv: case champ_delayVolEnv: case champ_attackVolEnv: case champ_holdVolEnv:
    case champ_decayVolEnv: case champ_releaseVolEnv: case champ_delayModLFO: case champ_delayVibLFO:
    case champ_delayModEnv2: case champ_attackModEnv2: case champ_holdModEnv2: case champ_decayModEnv2: case champ_releaseModEnv2:
    case champ_decay2VolEnv: case champ_fadeModLFO: case champ_fadeVibLFO: case champ_delayVoice:
        return "timecents";
    case champ_modLfoStartPhase: case champ_vibLfoStartPhase:
        return "degrees";
    case champ_keynumToModEnv2Hold: case champ_keynumToModEnv2Decay:
    case champ_keynumToModEnvHold: case champ_keynumToModEnvDecay: case champ_keynumToVolEnvHold:
    case champ_keynumToVolEnvDecay:
        return "timecents per key";
    case champ_coarseTune:
        return "semitones";
    default:
        return "cents";
    }
}

QJsonObject McpModulators::toJson(EltID idMod)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    QJsonObject result = toJson(sm->getModulator(idMod));
    result.insert("id", McpUtils::idToString(idMod));
    return result;
}

QJsonObject McpModulators::toJson(const ModulatorData &modulator)
{
    QJsonObject result;
    result["source"] = sourceToJson(modulator.srcOper, modulator.extension.srcCurve);
    result["amount_source"] = sourceToJson(modulator.amtSrcOper, modulator.extension.amtSrcCurve);

    quint16 destination = modulator.destOper;
    if (destination >= 32768)
    {
        result["destination"] = QString("mod%1").arg(destination - 32768);
        result["amount_unit"] = "contribution to the linked modulator";
    }
    else
    {
        QString name = McpAttributes::getName(static_cast<AttributeType>(destination));
        result["destination"] = name.isEmpty() ? QJsonValue(static_cast<int>(destination)) : QJsonValue(name);
        result["amount_unit"] = nativeUnit(static_cast<AttributeType>(destination));
    }
    result["amount"] = modulator.amount;
    result["transform"] = modulator.transOper == absolute_value ? "absolute" : "linear";
    return result;
}

QJsonObject McpModulators::getDefaults(int indexSf2)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    QJsonObject result;
    EltID idSf2(elementSf2, indexSf2);
    if (sm->get(idSf2, champ_customDefaultMods).wValue != 0)
    {
        result["origin"] = "soundfont";
        result["modulators"] = getAll(idSf2);
    }
    else
    {
        // Standard list, with the velocity to filter cutoff chosen in the settings
        result["origin"] = "sf2_specification";
        QJsonArray modulators;
        foreach (const ModulatorData &modulator, sm->getDefaultModulators(indexSf2))
            modulators.append(toJson(modulator));
        result["modulators"] = modulators;
    }
    return result;
}

void McpModulators::setDefaults(int indexSf2, bool ownList, const QJsonArray * modulators)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    EltID idSf2(elementSf2, indexSf2);
    if (!ownList)
    {
        if (sm->getFormat(indexSf2) == FORMAT_SFE)
            throw McpException("a soundfont in the SFe format always has its own list");
        sm->customizeDefaultModulators(indexSf2, false);
        return;
    }

    // Own list, starting with the default modulators of the specification
    sm->customizeDefaultModulators(indexSf2, true);
    if (modulators == nullptr)
        return;

    // Replaced by the modulators given
    EltID idMod(elementSf2Mod, indexSf2);
    foreach (int i, sm->getSiblings(idMod))
    {
        idMod.indexMod = i;
        sm->remove(idMod);
    }
    for (int i = 0; i < modulators->count(); i++)
    {
        if (!modulators->at(i).isObject())
            throw McpException(QString("\"modulators\": item %1 is not an object").arg(i));
        add(idSf2, modulators->at(i).toObject());
    }
}

EltID McpModulators::add(EltID idParent, QJsonObject description)
{
    if (!description.contains("source") || !description.contains("destination") || !description.contains("amount"))
        throw McpException("a new modulator needs at least \"source\", \"destination\" and \"amount\"");

    EltID idMod = getModId(idParent, -1);
    idMod.indexMod = SoundfontManager::getInstance()->add(idMod);
    if (idMod.indexMod < 0)
        throw McpException("cannot add a modulator");

    // Default values, then the description
    QJsonObject complete;
    complete["amount_source"] = "none";
    complete["transform"] = "linear";
    for (QJsonObject::const_iterator it = description.constBegin(); it != description.constEnd(); ++it)
        complete[it.key()] = it.value();
    update(idMod, complete);
    return idMod;
}

bool McpModulators::isLink(SFModulator source)
{
    return !source.CC && source.Index == GC_link;
}

QList<EltID> McpModulators::getInputs(EltID idMod)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    QList<EltID> result;
    EltID idOther = idMod;
    foreach (int i, sm->getSiblings(idMod))
    {
        idOther.indexMod = i;
        if (i != idMod.indexMod && sm->get(idOther, champ_sfModDestOper).wValue == 32768 + idMod.indexMod)
            result << idOther;
    }
    return result;
}

void McpModulators::removeInputs(EltID idMod)
{
    foreach (EltID idInput, getInputs(idMod))
        SoundfontManager::getInstance()->disconnectModulator(idInput);
}

void McpModulators::updateLinkSource(EltID idMod, quint16 destination)
{
    if (destination < 32768)
        return;
    SoundfontManager * sm = SoundfontManager::getInstance();
    EltID idTarget = idMod;
    idTarget.indexMod = destination - 32768;
    if (!sm->getSiblings(idMod).contains(idTarget.indexMod))
        return;

    // The shape, polarity and direction are kept
    AttributeValue value = sm->get(idTarget, champ_sfModSrcOper);
    bool linked = !getInputs(idTarget).isEmpty();
    if (linked == isLink(value.sfModValue))
        return;
    value.sfModValue.CC = false;
    value.sfModValue.Index = linked ? GC_link : GC_noController;
    sm->set(idTarget, champ_sfModSrcOper, value);
}

void McpModulators::updateCurve(EltID idMod, SFModulator source, QJsonValue description, QString fieldName)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    const bool isSfe = sm->getFormat(idMod.indexSf2) == FORMAT_SFE;
    if (!isSfe && !source.CC && source.Index == GC_modulationDepthRange)
        throw McpException("\"" + fieldName + "\": \"modulation_depth_range\" only exists in the SFe format");

    ModulatorData modulator = sm->getModulator(idMod);
    const bool isAmount = (fieldName == "amount_source");
    (isAmount ? modulator.amtSrcOper : modulator.srcOper) = source;
    quint32 curve = 0;
    if (source.Type == typeCustom)
    {
        if (!isSfe)
            throw McpException("\"" + fieldName + "\": the custom curves only exist in the SFe format");
        const int number = description.toObject().value("curve").toInt(-1);
        if (number < 0 || number >= static_cast<int>(sm->getSoundfonts()->getSoundfont(idMod.indexSf2)->getCurves().size()))
            throw McpException("\"" + fieldName + "\": \"curve\" must be the number of a curve of the soundfont (see set_curve)");
        curve = static_cast<quint32>(number);
    }
    (isAmount ? modulator.extension.amtSrcCurve : modulator.extension.srcCurve) = curve;
    modulator.extension.isSet = (modulator.srcOper.Type == typeCustom || modulator.amtSrcOper.Type == typeCustom);
    sm->setModulatorExtension(idMod, modulator.extension);
}

void McpModulators::update(EltID idMod, QJsonObject description)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    AttributeValue value;

    for (QJsonObject::const_iterator it = description.constBegin(); it != description.constEnd(); ++it)
    {
        QString key = it.key();
        if (key == "source" || key == "amount_source")
        {
            value.sfModValue = readSource(it.value(), key);
            updateCurve(idMod, value.sfModValue, it.value(), key);
            if (key == "source" && !isLink(value.sfModValue) && isLink(sm->get(idMod, champ_sfModSrcOper).sfModValue))
                removeInputs(idMod);
            sm->set(idMod, key == "source" ? champ_sfModSrcOper : champ_sfModAmtSrcOper, value);
        }
        else if (key == "destination")
        {
            quint16 destination;
            static QRegularExpression modRegex("^mod(\\d+)$");
            QRegularExpressionMatch match = modRegex.match(it.value().toString());
            if (match.hasMatch())
            {
                // Link to another modulator of the same element
                EltID idTarget = idMod;
                idTarget.indexMod = match.captured(1).toInt();
                if (idTarget.indexMod == idMod.indexMod || !sm->isValid(idTarget))
                    throw McpException("\"destination\": modulator " + match.captured(0) + " doesn't exist");
                destination = static_cast<quint16>(32768 + idTarget.indexMod);
            }
            else if (it.value().isString())
            {
                AttributeType champ = McpAttributes::getChamp(it.value().toString());
                if (champ == champ_unknown || champ == champ_keyRange || champ == champ_velRange)
                    throw McpException("\"destination\": unknown parameter \"" + it.value().toString() + "\"");
                if (McpAttributes::isSfeOnly(champ) && sm->getFormat(idMod.indexSf2) != FORMAT_SFE)
                    throw McpException("\"destination\": \"" + it.value().toString() + "\" only exists in the SFe format");
                destination = static_cast<quint16>(champ);
            }
            else if (it.value().isDouble() && it.value().toInt(-1) >= 0 && it.value().toInt(-1) < champ_endOper)
                destination = static_cast<quint16>(it.value().toInt());
            else
                throw McpException("\"destination\" must be a parameter name or \"modN\"");
            quint16 oldDestination = sm->get(idMod, champ_sfModDestOper).wValue;
            value.wValue = destination;
            sm->set(idMod, champ_sfModDestOper, value);
            if (destination != oldDestination)
                updateLinkSource(idMod, oldDestination);
            updateLinkSource(idMod, destination);
        }
        else if (key == "amount")
        {
            double amount = it.value().toDouble(1e9);
            if (!it.value().isDouble() || amount < -32768 || amount > 32767)
                throw McpException("\"amount\" must be an integer between -32768 and 32767");
            value.shValue = static_cast<int16_t>(qRound(amount));
            sm->set(idMod, champ_modAmount, value);
        }
        else if (key == "transform")
        {
            QString transform = it.value().toString();
            if (transform != "linear" && transform != "absolute")
                throw McpException("\"transform\" must be \"linear\" or \"absolute\"");
            value.sfTransValue = (transform == "absolute" ? absolute_value : linear);
            sm->set(idMod, champ_sfModTransOper, value);
        }
        else if (key != "id" && key != "amount_unit")
            throw McpException("unknown modulator field \"" + key + "\"");
    }
}
