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
        // Controllers that are not allowed
        return source.Index == 0 || source.Index == 6 || source.Index == 32 || source.Index == 38 ||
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

double SfeRules::getSourceOutput(const SFModulator &source, double value, const SfeCurve * curve)
{
    // The switch does not reverse its value
    if (source.Type == typeSwitch)
    {
        const bool isOn = (value >= 8192.0) != source.isDescending;
        return isOn ? 1.0 : (source.isBipolar ? -1.0 : 0.0);
    }

    const double x = source.isDescending ? 16384.0 - value : value;
    if (source.Type == typeCustom)
    {
        if (curve == nullptr || curve->points.empty())
            return 0.0;

        // Linear interpolation, the last point being used among the ones having the same x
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

    // Curves of the sf2 format, mirrored around the center if the source is bipolar
    const double signedValue = source.isBipolar ? (x - 8192.0) / 8192.0 : x / 16384.0;
    const double absoluteValue = std::fabs(signedValue);
    double output = absoluteValue;
    if (source.Type == typeConcave)
        output = absoluteValue >= 1.0 ? 1.0 : std::min(1.0, -5.0 / 12.0 * std::log10(1.0 - absoluteValue));
    else if (source.Type == typeConvex)
        output = absoluteValue <= 0.0 ? 0.0 : std::max(0.0, 1.0 + 5.0 / 12.0 * std::log10(absoluteValue));
    return signedValue < 0.0 ? -output : output;
}

double SfeRules::fromMidi7(int value)
{
    return value <= 64 ? 128.0 * std::max(0, value) : std::floor(8192.0 + 8192.0 * (std::min(value, 127) - 64) / 63.0 + 0.5);
}

double SfeRules::fromMidi14(int value)
{
    return value <= 8192 ? std::max(0, value) : std::floor(8192.0 + 8192.0 * (std::min(value, 16383) - 8192) / 8191.0 + 0.5);
}
