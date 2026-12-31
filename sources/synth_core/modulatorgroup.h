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

class ModulatorGroup
{
public:
    // The context gives the default modulators and the values of the MIDI controllers
    ModulatorGroup(ModulatedParameter * parameters, bool isPrst, const VoiceContext * context);

    // Remove all modulators (sample level)
    void clear();

    // Initialize with keys and vel
    // The default modulators are the ones of the soundfont, or the ones of the context if null
    void initialize(int channel, int initialKey, int keyForComputation, int velForComputation, ISynthSoundfont * soundfont);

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

    // Compute the modulations and apply them on the parameters
    void process();

private:
    // Find the target of each modulator of a list: position in the list, TARGET_PARAMETER or TARGET_IGNORED
    static void findTargets(const ModulatorData * const modData, int modulatorNumber, int * targets);

    // Compare a modulator of a list and all modulators linked to it with an existing modulator
    // If they are the same, "matches" contains the position of the existing modulator for each modulator of the chain
    bool isSameChain(const ModulatorData * const modData, int modulatorNumber, const int * targets,
                     int position, int existingPosition, int * matches) const;

    ModulatedParameter * _parameters;
    bool _isPrst;
    const VoiceContext * _context;
    int _channel, _initialKey, _keyForComputation, _velForComputation;
    ParameterModulator _modulators[MAX_NUMBER_OF_PARAMETER_MODULATORS];
    int _numberOfParameterModulators;
};

#endif // MODULATORGROUP_H
