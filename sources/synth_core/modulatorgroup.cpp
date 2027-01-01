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

#include "modulatorgroup.h"
#include "modulatedparameter.h"
#include "parametermodulator.h"
#include "voicecontext.h"
#include "isynthsoundfont.h"
#include "sferules.h"

// Targets of the modulators that are not linked to another modulator
static const int TARGET_PARAMETER = -1;
static const int TARGET_IGNORED = -2;

ModulatorGroup::ModulatorGroup(ModulatedParameter *parameters, bool isPrst, const VoiceContext * context) :
    _parameters(parameters),
    _sfeParameters(nullptr),
    _curves(nullptr),
    _isPrst(isPrst),
    _context(context)
{
}

void ModulatorGroup::clear()
{
    _numberOfParameterModulators = 0;
}

void ModulatorGroup::initialize(int channel, int initialKey, int keyForComputation, int velForComputation, ISynthSoundfont * soundfont,
                                SfeParameters * sfeParameters)
{
    _channel = channel;
    _initialKey = initialKey;
    _keyForComputation = keyForComputation;
    _velForComputation = velForComputation;
    _sfeParameters = sfeParameters;
    _curves = (sfeParameters == nullptr || soundfont == nullptr) ? nullptr : &soundfont->getCurves();

    // Load default modulators at the instrument level
    _numberOfParameterModulators = 0;
    if (_isPrst)
        return;

    ISynthZone * defaultModulators = (soundfont == nullptr ? nullptr : soundfont->getDefaultModulators());
    if (defaultModulators == nullptr)
    {
        // Default modulators of the sf2 format
        int number;
        const ModulatorData * const defaultModData = _context->getDefaultModulators(
            soundfont == nullptr ? VEL_TO_FILTER_2_04 : soundfont->getVelToFilterType(), number);
        loadModulators(defaultModData, number);
    }
    else
    {
        // The soundfont has its own list, replacing the other one
        // Loaded at once so that the modulators linked to another one find it
        ModulatorData modData[MAX_NUMBER_OF_PARAMETER_MODULATORS];
        int number = 0;
        ModulatorData * modulatorData;
        for (int i = 0; i < defaultModulators->getModulatorCount() && number < MAX_NUMBER_OF_PARAMETER_MODULATORS; i++)
            if ((modulatorData = defaultModulators->getModulatorData(i)) != nullptr)
                modData[number++] = *modulatorData;
        loadModulators(modData, number);
    }
}

bool ModulatorGroup::areIdentical(const ModulatorData &modulator1, const ModulatorData &modulator2) const
{
    if (_curves == nullptr)
        return modulator1 == modulator2;
    const uint32_t curves1[2] = { modulator1.extension.srcCurve, modulator1.extension.amtSrcCurve };
    const uint32_t curves2[2] = { modulator2.extension.srcCurve, modulator2.extension.amtSrcCurve };
    return SfeRules::areModulatorsIdentical(modulator1, curves1, modulator2, curves2, *_curves);
}

void ModulatorGroup::findTargets(const ModulatorData * const modData, int modulatorNumber, int * targets) const
{
    for (int i = 0; i < modulatorNumber; ++i)
    {
        targets[i] = TARGET_IGNORED;
        if (_curves != nullptr && SfeRules::isModulatorIgnored(modData[i], _isPrst, *_curves))
            continue;
        uint16_t output = modData[i].destOper;
        if (output < (_curves == nullptr ? static_cast<int>(champ_endOper) : GENERATOR_COUNT))
            targets[i] = TARGET_PARAMETER;
        else if (output >= 32768)
        {
            // The target is another modulator of the list, whose source must be "link" (otherwise it keeps its own source
            // and the modulator linked to it is ignored)
            for (int j = 0; j < modulatorNumber; ++j)
            {
                if (i != j && modData[j].index == output - 32768)
                {
                    if (!modData[j].srcOper.CC && modData[j].srcOper.Index == GC_link)
                        targets[i] = j;
                    break;
                }
            }
        }
    }

    // Ignore the modulators of a cycle or linked to a cycle: they never reach a parameter
    for (int i = 0; i < modulatorNumber; ++i)
    {
        int current = i;
        for (int count = 0; current >= 0 && count < modulatorNumber; ++count)
            current = targets[current];
        if (current >= 0)
            targets[i] = TARGET_IGNORED;
    }

    ignoreUnusedModulators(modData, modulatorNumber, targets);

    // Among identical modulators, only the last one is kept, whatever is linked to them
    for (int i = 0; i < modulatorNumber; ++i)
        for (int j = i + 1; j < modulatorNumber && targets[i] != TARGET_IGNORED; ++j)
            if (targets[j] == targets[i] && modData[j].destOper == modData[i].destOper &&
                areIdentical(modData[j], modData[i]))
                targets[i] = TARGET_IGNORED;

    // The modulators linked to the ones that have just been ignored are not used anymore
    ignoreUnusedModulators(modData, modulatorNumber, targets);
}

void ModulatorGroup::ignoreUnusedModulators(const ModulatorData * const modData, int modulatorNumber, int * targets)
{
    // Ignore the modulators linked to an ignored modulator, and the links that receive nothing
    bool changed;
    do {
        changed = false;
        for (int i = 0; i < modulatorNumber; ++i)
        {
            if (targets[i] == TARGET_IGNORED)
                continue;

            bool ignored = (targets[i] >= 0 && targets[targets[i]] == TARGET_IGNORED);
            if (!ignored && !modData[i].srcOper.CC && modData[i].srcOper.Index == GC_link)
            {
                ignored = true;
                for (int j = 0; j < modulatorNumber && ignored; ++j)
                    ignored = (targets[j] != i);
            }
            if (ignored)
            {
                targets[i] = TARGET_IGNORED;
                changed = true;
            }
        }
    } while (changed);
}

int ModulatorGroup::removeInputs(int position)
{
    // Keep the modulators that are not linked to the modulator "position", directly or not
    bool kept[MAX_NUMBER_OF_PARAMETER_MODULATORS];
    int newPositions[MAX_NUMBER_OF_PARAMETER_MODULATORS];
    int number = 0;
    for (int i = 0; i < _numberOfParameterModulators; ++i)
    {
        const ParameterModulator * current = _modulators[i].getOutputModulator();
        while (current != nullptr && current != &_modulators[position])
            current = current->getOutputModulator();
        kept[i] = (current == nullptr);
        newPositions[i] = number;
        if (kept[i])
            number++;
    }

    // Move them, the target of a kept modulator being also kept
    for (int i = 0; i < _numberOfParameterModulators; ++i)
    {
        if (!kept[i])
            continue;
        const ParameterModulator * target = _modulators[i].getOutputModulator();
        int targetPosition = (target == nullptr ? -1 : static_cast<int>(target - _modulators));
        if (newPositions[i] != i)
            _modulators[newPositions[i]] = _modulators[i];
        if (targetPosition >= 0)
            _modulators[newPositions[i]].moveOutput(&_modulators[newPositions[targetPosition]]);
    }

    _numberOfParameterModulators = number;
    return newPositions[position];
}

void ModulatorGroup::loadModulators(const ModulatorData * const modData, int modulatorNumber)
{
    if (modulatorNumber > MAX_NUMBER_OF_PARAMETER_MODULATORS)
        modulatorNumber = MAX_NUMBER_OF_PARAMETER_MODULATORS;

    int targets[MAX_NUMBER_OF_PARAMETER_MODULATORS];
    findTargets(modData, modulatorNumber, targets);

    // Load each modulator targeting a parameter, along with all modulators linked to it, directly or not
    for (int i = 0; i < modulatorNumber; ++i)
    {
        if (targets[i] != TARGET_PARAMETER)
            continue;

        // Modulators of the chain
        bool inChain[MAX_NUMBER_OF_PARAMETER_MODULATORS];
        int chainSize = 0;
        for (int j = 0; j < modulatorNumber; ++j)
        {
            int current = j;
            while (current >= 0 && current != i)
                current = targets[current];
            inChain[j] = (current == i);
            if (inChain[j])
                chainSize++;
        }

        // Possibly overwrite an identical modulator, comparing only the modulators that target the parameter (sf2
        // specifications): the modulators linked to the previous one are then ignored
        int existingPosition = -1;
        for (int j = 0; j < _numberOfParameterModulators && existingPosition < 0; ++j)
            if (_modulators[j].getOutputModulator() == nullptr && _modulators[j].isIdentical(modData[i], _curves))
                existingPosition = j;
        if (existingPosition >= 0)
            existingPosition = removeInputs(existingPosition);

        // Load the modulators, if there is enough room for the whole chain
        int newModulatorNumber = chainSize - (existingPosition >= 0 ? 1 : 0);
        if (_numberOfParameterModulators + newModulatorNumber > MAX_NUMBER_OF_PARAMETER_MODULATORS)
            continue;
        int positions[MAX_NUMBER_OF_PARAMETER_MODULATORS];
        for (int j = 0; j < modulatorNumber; ++j)
        {
            if (!inChain[j])
                continue;
            positions[j] = (j == i && existingPosition >= 0) ? existingPosition : _numberOfParameterModulators++;
            _modulators[positions[j]].initialize(modData[j], _isPrst, _context, _channel, _initialKey, _keyForComputation, _velForComputation,
                                                 _curves);
        }

        // Link the outputs
        for (int j = 0; j < modulatorNumber; ++j)
        {
            if (!inChain[j])
                continue;
            if (j == i)
            {
                // With the SFe rules, the modulations go to other parameters (process)
                if (_sfeParameters == nullptr)
                    _modulators[positions[j]].setOutput(&_parameters[modData[j].destOper]);
            }
            else
                _modulators[positions[j]].setOutput(&_modulators[positions[targets[j]]]);
        }
    }
}

void ModulatorGroup::initializeModulatorInputs()
{
    for (int i = 0; i < _numberOfParameterModulators; ++i)
        _modulators[i].initializeInputs();
}

void ModulatorGroup::process()
{
    // Initialize the modulator computation
    for (int i = 0; i < _numberOfParameterModulators; ++i)
        _modulators[i].initializeComputation();

    // Compute the output of the modulators, as long as everything has not been completed
    // or until a maximum is reached (in the case of a loop)
    bool ok;
    int count = 0;
    do {
        ok = true;
        for (int i = 0; i < _numberOfParameterModulators; ++i)
            ok &= _modulators[i].computeOutput(_sfeParameters, _curves);
    } while (!ok && count++ < _numberOfParameterModulators);
}

bool ModulatorGroup::processPolyPressureChanged(int pressure)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processPolyPressureChanged(pressure);
    return change;
}

bool ModulatorGroup::processMonoPressureChanged(int value)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processMonoPressureChanged(value);
    return change;
}

bool ModulatorGroup::processControllerChanged(int num, int value)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processControllerChanged(num, value);
    return change;
}

bool ModulatorGroup::processBendChanged(float value)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processBendChanged(value);
    return change;
}

bool ModulatorGroup::processBendSensitivityChanged(float semitones)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processBendSensitivityChanged(semitones);
    return change;
}

bool ModulatorGroup::processModulationDepthRangeChanged(int value)
{
    bool change = false;
    for (int i = 0; i < _numberOfParameterModulators; i++)
        change |= _modulators[i].processModulationDepthRangeChanged(value);
    return change;
}
