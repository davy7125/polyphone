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

#ifndef PARAMETERMODULATOR_H
#define PARAMETERMODULATOR_H

#include "attributetypes.h"
#include "synthconstants.h"
#include <vector>
class ModulatedParameter;
class VoiceContext;
class SfeParameters;
struct SfeCurve;

class ParameterModulator
{
public:
    ParameterModulator() {}

    // Initialize a modulator, the context giving the values of the MIDI controllers
    // The curves are null for the sf2 rules. With the SFe rules, a source has a value from 0 to 16383 (SfeRules).
    void initialize(const ModulatorData &modData, bool isPrst, const VoiceContext * context,
                    int channel, int initialKey, int keyForComputation, int velForComputation,
                    const std::vector<SfeCurve> * curves);

    // True if everything is the same except the amount
    bool isIdentical(const ModulatorData &modData, const std::vector<SfeCurve> * curves) const;

    // Modulator receiving the output, null if the output is a parameter
    const ParameterModulator * getOutputModulator() const { return _outputModulator; }

    // Update the output after the modulator receiving it has been moved
    void moveOutput(ParameterModulator * modulator) { _outputModulator = modulator; }

    // Set the output
    void setOutput(ModulatedParameter * parameter);
    void setOutput(ParameterModulator * modulator);

    // Read all inputs (before the first computation)
    void initializeInputs();

    // Update from MIDI signals
    bool processPolyPressureChanged(int pressure);
    bool processMonoPressureChanged(int value);
    bool processControllerChanged(int num, int value);
    bool processBendChanged(float value);
    bool processBendSensitivityChanged(float semitones);
    bool processModulationDepthRangeChanged(int value);

    // Initialize a computation
    void initializeComputation();

    // Compute the output
    // Return true if OK
    // Return false if at least one input is not known yet (linked modulators)
    // With the SFe rules: parameters receiving the modulations and curves (null otherwise)
    bool computeOutput(SfeParameters * sfeParameters, const std::vector<SfeCurve> * curves);

private:
    // Input coming from another modulator
    void setInput(double value, int min, int max);

    // Add 1 to the number of input to wait before computing the result
    void waitForAnInput() { _inputNumber++; }

    // Get a current input value
    double getValue(SFModulator sfMod);

    // Input of a source for a 7-bit value, and for the pitch wheel (-1 to 1) and its sensitivity (semitones)
    double fromValue(int value) const;
    double fromBend(float value) const;
    double fromSensitivity(float semitones) const;

    ModulatorBase _data;
    uint32_t _curves[2]; // Indexes of the curves of both sources (SFe)

    int _inputNumber, _inputCount, _minSum, _maxSum;
    bool _computed;
    double _input1, _input2;
    ModulatedParameter * _outputParameter;
    ParameterModulator * _outputModulator;
    bool _isPrst;
    bool _isSfe;
    const VoiceContext * _context;

    // Distinction between the initial key that triggered the sound (still useful for the aftertouch)
    // and the value used for the modulators (keynum and velocity might be overridden)
    int _channel, _initialKey, _keyForComputation, _velForComputation;
};

#endif // PARAMETERMODULATOR_H
