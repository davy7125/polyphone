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

#ifndef MODULATORGROUP_H
#define MODULATORGROUP_H

#include "attributetypes.h"
#include "synthconstants.h"
#include "parametermodulator.h"
class ISynthSoundfont;
class ModulatedParameter;
class VoiceContext;
class SfeParameters;
struct SfeCurve;

class ModulatorGroup
{
public:
    // The context gives the default modulators and the values of the MIDI controllers
    ModulatorGroup(ModulatedParameter * parameters, bool isPrst, const VoiceContext * context);

    // Remove all modulators (sample level)
    void clear();

    // Initialize with keys and vel
    // The default modulators are the ones of the soundfont, or the ones of the context if null
    // With the SFe rules, the modulations are applied on sfeParameters (null otherwise) instead of the parameters
    void initialize(int channel, int initialKey, int keyForComputation, int velForComputation, ISynthSoundfont * soundfont,
                    SfeParameters * sfeParameters);

    // Load modulators from the instrument or preset level
    void loadModulators(const ModulatorData * const modData, int modulatorNumber);

    // Before the first computation, load all the input values
    void initializeModulatorInputs();

    // Possible updates from the MIDI input
    bool processPolyPressureChanged(int pressure);
    bool processMonoPressureChanged(int value);
    bool processControllerChanged(int num, int value);
    bool processBendChanged(float value);
    bool processBendSensitivityChanged(float semitones);
    bool processModulationDepthRangeChanged(int value);

    // Compute the modulations and apply them on the parameters
    void process();

private:
    // Find the target of each modulator of a list: position in the list, TARGET_PARAMETER or TARGET_IGNORED
    void findTargets(const ModulatorData * const modData, int modulatorNumber, int * targets) const;

    bool areIdentical(const ModulatorData &modulator1, const ModulatorData &modulator2) const;

    // Ignore the modulators linked to an ignored modulator, and the links that receive nothing
    static void ignoreUnusedModulators(const ModulatorData * const modData, int modulatorNumber, int * targets);

    // Remove all modulators linked to an existing modulator, directly or not, and return its new position
    int removeInputs(int position);

    ModulatedParameter * _parameters;
    SfeParameters * _sfeParameters;
    const std::vector<SfeCurve> * _curves; // SFe rules, null otherwise
    bool _isPrst;
    const VoiceContext * _context;
    int _channel, _initialKey, _keyForComputation, _velForComputation;
    ParameterModulator _modulators[MAX_NUMBER_OF_PARAMETER_MODULATORS];
    int _numberOfParameterModulators;
};

#endif // MODULATORGROUP_H
