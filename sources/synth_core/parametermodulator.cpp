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

#include "parametermodulator.h"
#include "modulatedparameter.h"
#include "voicecontext.h"
#include "sfeparameters.h"
#include "sferules.h"

void ParameterModulator::initialize(const ModulatorData &modData, bool isPrst, const VoiceContext * context,
                                    int channel, int initialKey, int keyForComputation, int velForComputation,
                                    const std::vector<SfeCurve> * curves)
{
    _data = modData;
    _isSfe = (curves != nullptr);
    _curves[0] = modData.extension.srcCurve;
    _curves[1] = modData.extension.amtSrcCurve;

    _inputNumber = 0;
    _outputParameter = nullptr;
    _outputModulator = nullptr;
    _isPrst = isPrst;
    _context = context;
    _channel = channel;
    _initialKey = initialKey;
    _input1 = 0.0;
    _input2 = 0.0;
    _keyForComputation = keyForComputation;
    _velForComputation = velForComputation;
}

bool ParameterModulator::isIdentical(const ModulatorData &modData, const std::vector<SfeCurve> * curves) const
{
    if (curves == nullptr)
        return _data == modData;
    const uint32_t otherCurves[2] = { modData.extension.srcCurve, modData.extension.amtSrcCurve };
    return SfeRules::areModulatorsIdentical(_data, _curves, modData, otherCurves, *curves);
}

void ParameterModulator::setOutput(ModulatedParameter * parameter)
{
    _outputModulator = nullptr;
    _outputParameter = parameter;
}

void ParameterModulator::setOutput(ParameterModulator * modulator)
{
    _outputParameter = nullptr;
    _outputModulator = modulator;
    _outputModulator->waitForAnInput();
}

double ParameterModulator::fromValue(int value) const
{
    return _isSfe ? SfeRules::fromMidi7(value) : value;
}

double ParameterModulator::fromBend(float value) const
{
    return _isSfe ? SfeRules::fromMidi14(static_cast<int>(std::lround(8192.0 * (static_cast<double>(value) + 1.0)))) :
                    64.0 * (static_cast<double>(value) + 1.0);
}

double ParameterModulator::fromSensitivity(float semitones) const
{
    return _isSfe ? SfeRules::fromMidi14(static_cast<int>(static_cast<double>(semitones) * 128.0 + 0.01)) : static_cast<double>(semitones);
}

void ParameterModulator::initializeInputs()
{
    if (_inputNumber == 0)
        _input1 = getValue(_data.srcOper);
    _input2 = getValue(_data.amtSrcOper);
}

bool ParameterModulator::processPolyPressureChanged(int pressure)
{
    bool change = false;
    if (!_data.srcOper.CC && _data.srcOper.Index == GC_polypressure)
    {
        _input1 = fromValue(pressure);
        change = true;
    }
    if (!_data.amtSrcOper.CC && _data.amtSrcOper.Index == GC_polypressure)
    {
        _input2 = fromValue(pressure);
        change = true;
    }
    return change;
}

bool ParameterModulator::processMonoPressureChanged(int value)
{
    bool change = false;
    if (!_data.srcOper.CC && _data.srcOper.Index == GC_channelPressure)
    {
        _input1 = fromValue(value);
        change = true;
    }
    if (!_data.amtSrcOper.CC && _data.amtSrcOper.Index == GC_channelPressure)
    {
        _input2 = fromValue(value);
        change = true;
    }
    return change;
}

bool ParameterModulator::processControllerChanged(int num, int value)
{
    bool change = false;
    if (_data.srcOper.CC && _data.srcOper.Index == num)
    {
        _input1 = fromValue(value);
        change = true;
    }
    if (_data.amtSrcOper.CC && _data.amtSrcOper.Index == num)
    {
        _input2 = fromValue(value);
        change = true;
    }
    return change;
}

bool ParameterModulator::processBendChanged(float value)
{
    bool change = false;
    if (!_data.srcOper.CC && _data.srcOper.Index == GC_pitchWheel)
    {
        _input1 = fromBend(value);
        change = true;
    }
    if (!_data.amtSrcOper.CC && _data.amtSrcOper.Index == GC_pitchWheel)
    {
        _input2 = fromBend(value);
        change = true;
    }
    return change;
}

bool ParameterModulator::processModulationDepthRangeChanged(int value)
{
    if (!_isSfe)
        return false;
    bool change = false;
    if (!_data.srcOper.CC && _data.srcOper.Index == GC_modulationDepthRange)
    {
        _input1 = SfeRules::fromMidi14(8 * value);
        change = true;
    }
    if (!_data.amtSrcOper.CC && _data.amtSrcOper.Index == GC_modulationDepthRange)
    {
        _input2 = SfeRules::fromMidi14(8 * value);
        change = true;
    }
    return change;
}

bool ParameterModulator::processBendSensitivityChanged(float semitones)
{
    bool change = false;
    if (!_data.srcOper.CC && _data.srcOper.Index == GC_pitchWheelSensitivity)
    {
        _input1 = fromSensitivity(semitones);
        change = true;
    }
    if (!_data.amtSrcOper.CC && _data.amtSrcOper.Index == GC_pitchWheelSensitivity)
    {
        _input2 = fromSensitivity(semitones);
        change = true;
    }
    return change;
}

void ParameterModulator::initializeComputation()
{
    if (_inputNumber > 0)
        _input1 = 0;
    _inputCount = 0;
    _minSum = 0;
    _maxSum = 0;
    _computed = false;
}

bool ParameterModulator::computeOutput(SfeParameters * sfeParameters, const std::vector<SfeCurve> * curves)
{
    if (_inputCount < _inputNumber)
        return false; // At least one input is not known yet, we need to wait

    if (_computed)
        return true; // Already computed

    // Compute input1
    double input1;
    bool noRange = false;
    if (_inputNumber > 0)
    {
        // Sum of the outputs of the linked modulators, rescaled from its whole possible range to the input range of the
        // shapes (0 to 128, or 0 to 16384 with the SFe rules, the end that the shapes turn into 1): the source then gives
        // a value from 0 to 1 or from -1 to 1 according to its polarity. No modulation if the range is empty (amounts of 0).
        noRange = (_maxSum <= _minSum);
        input1 = noRange ? 0 : (_isSfe ? 16384.0 : 128.0) * (_input1 - _minSum) / (_maxSum - _minSum);
    }
    else
        input1 = _input1;

    // Apply shapes
    double input2;
    if (_isSfe)
    {
        // The modulators having a curve that is not valid have been ignored
        auto getCurve = [curves](const SFModulator &source, uint32_t index) {
            return source.Type == typeCustom && curves != nullptr && index < curves->size() ? &(*curves)[index] : nullptr;
        };
        input1 = SfeRules::getSourceOutput(_data.srcOper, input1, getCurve(_data.srcOper, _curves[0]));
        input2 = SfeRules::getSourceOutput(_data.amtSrcOper, _input2, getCurve(_data.amtSrcOper, _curves[1]));
    }
    else
    {
        input1 = input1 < 0 ? 0 : _data.srcOper.applyShape(input1);
        input2 = _input2 < 0 ? 0 : _data.amtSrcOper.applyShape(_input2);
    }

    // Compute data
    double result = noRange ? 0 : input1 * input2 * _data.amount;
    if (_data.transOper == SFTransform::absolute_value && result < 0)
        result = -result;

    // Apply the output
    if (_outputModulator != nullptr)
    {
        // Compute min / max. Without an input range, this modulator has no effect: its own range doesn't count either
        int min = 0, max = 0;
        if (!noRange)
            _data.getRange(min, max);

        // Send the value to another modulator
        _outputModulator->setInput(result, min, max);
    }
    else if (sfeParameters != nullptr)
        sfeParameters->addModulation(_data.destOper, static_cast<float>(result));
    else if (_outputParameter != nullptr)
    {
        // Send the value to a parameter
        if (_isPrst)
            _outputParameter->addPrstModulation(result);
        else
            _outputParameter->addInstModulation(result);
    }

    // Computed!
    _computed = true;
    return true;
}

void ParameterModulator::setInput(double value, int min, int max)
{
    _input1 += value;
    _minSum += min;
    _maxSum += max;
    _inputCount++;
}

double ParameterModulator::getValue(SFModulator sfMod)
{
    // Default value
    double value = -1;
    IMidiValues * midiValues = _context->getMidiValues();

    if (sfMod.CC)
    {
        // Midi controllers
        value = fromValue(midiValues->getControllerValue(_channel, sfMod.Index));
    }
    else
    {
        // General controllers
        switch (sfMod.Index)
        {
        case GC_noController:
            // Treated as "1" (SF2 specifications): the end of the range, which the shapes turn into 1 (127 would give
            // 127 / 128 with a linear shape)
            value = _isSfe ? 16384 : 128;
            break;
        case GC_noteOnVelocity:
            value = fromValue(_velForComputation);
            break;
        case GC_noteOnKeyNumber:
            value = fromValue(_keyForComputation);
            break;
        case GC_polypressure:
            // After touch by key
            value = fromValue(_initialKey >= 0 ? midiValues->getPolyPressure(_channel, _initialKey) : 0);
            break;
        case GC_channelPressure:
            // After touch for the whole keyboard
            value = fromValue(midiValues->getMonoPressure(_channel));
            break;
        case GC_pitchWheel:
            value = fromBend(midiValues->getBendValue(_channel));
            break;
        case GC_pitchWheelSensitivity:
            value = fromSensitivity(midiValues->getBendSensitivityValue(_channel));
            break;
        case GC_modulationDepthRange:
            if (_isSfe)
                value = SfeRules::fromMidi14(8 * midiValues->getModulationDepthRange(_channel));
            break;
        case GC_link: default:
            // Link (the value will come later)
            break;
        }
    }

    return value;
}
