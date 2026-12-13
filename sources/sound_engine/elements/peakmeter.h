/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2024 Davy Triponney                                **
**                2014      Andrea Celani                                 **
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

#ifndef PEAKMETER_H
#define PEAKMETER_H

#include <QtGlobal>
#include <atomic>

// Highest absolute values of an audio stream, computed by the audio thread only while the meter is enabled and taken
// regularly by the main thread for a level meter
class PeakMeter
{
public:
    PeakMeter();

    // Executed by the main thread: peaks since the last call (linear values), the peaks being forgotten when the meter
    // is enabled
    void setEnabled(bool isEnabled);
    bool isEnabled() { return _isEnabled.load(std::memory_order_relaxed); }
    void take(float &left, float &right);

    // Executed by the audio thread, dataR being null with one channel (same peak for both sides)
    void process(const float * dataL, const float * dataR, quint32 len);
    void add(float left, float right);
    static void computePeaks(const float * dataL, const float * dataR, quint32 len, float &left, float &right);

private:
    static void update(std::atomic<float> &peak, float value);

    std::atomic<bool> _isEnabled;
    std::atomic<float> _left;
    std::atomic<float> _right;
};

#endif // PEAKMETER_H
