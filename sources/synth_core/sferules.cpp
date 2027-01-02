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

#include "sferules.h"

static bool isSourceIgnored(const SFModulator &source, uint32_t curve, bool isAmount, const std::vector<SfeCurve> &curves)
{
    if (source.Type > typeCustom || (source.Type == typeCustom && (curve >= curves.size() || !curves[curve].isValid())))
        return true;
    if (source.CC)
    {
        // Controllers that are not allowed: bank, data entry, LSB of other controllers, (N)RPN and channel modes
        return source.Index == 0 || source.Index == 6 || (source.Index >= 32 && source.Index <= 63) ||
               (source.Index >= 98 && source.Index <= 101) || source.Index >= 120;
    }
    switch (source.Index)
    {
    case GC_noController: case GC_noteOnVelocity: case GC_noteOnKeyNumber: case GC_polypressure: case GC_channelPressure:
    case GC_pitchWheel: case GC_pitchWheelSensitivity: case GC_modulationDepthRange:
        return false;
    case GC_link:
        return isAmount;
    default:
        return true;
    }
}

bool SfeRules::isModulatorIgnored(const ModulatorData &modulator, bool isPreset, const std::vector<SfeCurve> &curves)
{
    // Transform
    if (modulator.transOper != SFTransform::linear && modulator.transOper != SFTransform::absolute_value)
        return true;

    // Extended record: the only known reason is a custom curve
    const ModulatorData::Extension &extension = modulator.extension;
    const bool hasCurve = modulator.srcOper.Type == typeCustom || modulator.amtSrcOper.Type == typeCustom;
    if (extension.isSet != hasCurve || (extension.isSet && (extension.reserved[0] != 0 || extension.reserved[1] != 0)))
        return true;

    // Sources
    if (isSourceIgnored(modulator.srcOper, extension.srcCurve, false, curves) ||
        isSourceIgnored(modulator.amtSrcOper, extension.amtSrcCurve, true, curves))
        return true;

    // Destination: another modulator, or a generator whose value can change during a note
    if (modulator.destOper >= 32768)
        return false;
    switch (modulator.destOper)
    {
    case champ_keyRange: case champ_velRange: case champ_keynum: case champ_velocity:
    case champ_overridingRootKey: case champ_exclusiveClass: case champ_sampleModes:
        return true;
    default:
        return !isGenerator(modulator.destOper) || (isPreset && isInstrumentOnly(modulator.destOper));
    }
}

bool SfeRules::areModulatorsIdentical(const ModulatorBase &modulator1, const uint32_t curves1[2], const ModulatorBase &modulator2,
                                      const uint32_t curves2[2], const std::vector<SfeCurve> &curves)
{
    auto isSameCurve = [&curves](const SFModulator &source, uint32_t curve1, uint32_t curve2) {
        return source.Type != typeCustom || curve1 == curve2 ||
               (curve1 < curves.size() && curve2 < curves.size() && curves[curve1].points == curves[curve2].points);
    };
    return modulator1 == modulator2 && isSameCurve(modulator1.srcOper, curves1[0], curves2[0]) &&
           isSameCurve(modulator1.amtSrcOper, curves1[1], curves2[1]);
}

// Highest value of a source. Through a link, the curves are the ones of a 7-bit value: a linear modulator linked to another
// one then gives the same result as its source used directly.
static double getSourceMaximum(const SFModulator &source)
{
    if (source.CC)
        return 16256.0;
    switch (source.Index)
    {
    case GC_pitchWheel: case GC_pitchWheelSensitivity: case GC_modulationDepthRange:
        return 16383.0;
    case GC_link:
        return source.Type == typeLinear ? 16384.0 : 16256.0;
    default:
        return 16256.0;
    }
}

double SfeRules::getSourceOutput(const SFModulator &source, double value, const SfeCurve * curve)
{
    // No controller: always 1, except with a custom curve
    if (!source.CC && source.Index == GC_noController && source.Type != typeCustom)
        return 1.0;

    // The switch does not reverse its value
    if (source.Type == typeSwitch)
    {
        const bool isOn = (value >= 8192.0) != source.isDescending;
        return isOn ? 1.0 : (source.isBipolar ? -1.0 : 0.0);
    }

    if (source.Type == typeCustom)
    {
        if (curve == nullptr || curve->points.empty())
            return 0.0;

        // Linear interpolation, the last point being used among the ones having the same x
        const double x = source.isDescending ? 16384.0 - value : value;
        const std::vector<SfeCurve::Point> &points = curve->points;
        double y;
        if (x < points.front().x)
            y = points.front().y;
        else if (x >= points.back().x)
            y = points.back().y;
        else
        {
            size_t i = 0;
            while (i + 1 < points.size() && points[i + 1].x <= x)
                i++;
            y = points[i].y + (static_cast<double>(points[i + 1].y) - points[i].y) * (x - points[i].x) /
                                  (static_cast<double>(points[i + 1].x) - points[i].x);
        }
        return source.isBipolar ? (y - 8192.0) / 8192.0 : y / 16384.0;
    }

    // Curves of the sf2 format, for a position from 0 to 1. The highest value of a source gives less than 1 (127 / 128 for
    // 7 bits), except the bipolar curves which reach both ends as in the sf2 files.
    const double maximum = getSourceMaximum(source);
    auto applyCurve = [&source](double position, double limit) {
        position = std::max(0.0, position); // Possibly outside the range through a link
        if (source.Type == typeConcave)
            return position >= 1.0 ? limit : std::min(limit, -5.0 / 12.0 * std::log10(1.0 - position));
        return position <= 0.0 ? 0.0 : std::max(0.0, std::min(limit, 1.0 + 5.0 / 12.0 * std::log10(position)));
    };
    if (source.isBipolar)
    {
        // Mirrored around the center
        const double distance = source.isDescending ? 8192.0 - value : value - 8192.0;
        if (source.Type == typeLinear)
            return distance / 8192.0;
        const double output = applyCurve(std::min(1.0, 2.0 * std::fabs(distance) / maximum), 1.0);
        return distance < 0.0 ? -output : output;
    }
    const double x = source.isDescending ? maximum - value : value;
    return source.Type == typeLinear ? x / 16384.0 : applyCurve(x / maximum, maximum / 16384.0);
}

int SfeRules::getGeneratorOffset(int champ, int value)
{
    // The range of the values is the one of the generator, or a half or a quarter of it if it exceeds 8192 units: the
    // scales are the ones of the other synthesizers
    int scale;
    switch (champ)
    {
    case champ_modLfoToPitch: case champ_vibLfoToPitch: case champ_modEnvToPitch: case champ_modEnv2ToPitch:
    case champ_initialFilterFc: case champ_maxFilterFc:
    case champ_modLfoToFilterFc: case champ_vibLfoToFilterFc: case champ_modEnvToFilterFc: case champ_modEnv2ToFilterFc:
    case champ_delayModLFO: case champ_fadeModLFO: case champ_delayVibLFO: case champ_fadeVibLFO:
    case champ_delayModEnv: case champ_attackModEnv: case champ_holdModEnv: case champ_decayModEnv: case champ_releaseModEnv:
    case champ_delayVolEnv: case champ_attackVolEnv: case champ_holdVolEnv: case champ_decayVolEnv: case champ_releaseVolEnv:
    case champ_delayModEnv2: case champ_attackModEnv2: case champ_holdModEnv2: case champ_decayModEnv2: case champ_releaseModEnv2:
    case champ_decay2VolEnv: case champ_delayVoice:
        scale = 2;
        break;
    case champ_freqModLFO: case champ_freqVibLFO:
        scale = 4;
        break;
    case champ_keyRange: case champ_velRange: case champ_keynum: case champ_velocity: case champ_overridingRootKey:
    case champ_exclusiveClass: case champ_sampleModes:
    case champ_filterType: case champ_modLfoWaveform: case champ_vibLfoWaveform: case champ_ignoreNoteOff:
        return 0; // Not a value, or not modified during a note
    default:
        if (!isGenerator(champ))
            return 0;
        scale = 1;
        break;
    }
    return scale * (value - 8192);
}
