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

#include "peakmeter.h"
#include <cmath>

PeakMeter::PeakMeter() :
    _isEnabled(false),
    _left(0),
    _right(0)
{}

void PeakMeter::setEnabled(bool isEnabled)
{
    if (isEnabled)
    {
        _left.store(0, std::memory_order_relaxed);
        _right.store(0, std::memory_order_relaxed);
    }
    _isEnabled.store(isEnabled, std::memory_order_relaxed);
}

void PeakMeter::take(float &left, float &right)
{
    left = _left.exchange(0, std::memory_order_relaxed);
    right = _right.exchange(0, std::memory_order_relaxed);
}

void PeakMeter::process(const float * dataL, const float * dataR, quint32 len)
{
    if (!this->isEnabled())
        return;

    float left, right;
    computePeaks(dataL, dataR, len, left, right);
    this->add(left, right);
}

void PeakMeter::add(float left, float right)
{
    update(_left, left);
    update(_right, right);
}

void PeakMeter::computePeaks(const float * dataL, const float * dataR, quint32 len, float &left, float &right)
{
    left = 0;
    right = 0;
    for (quint32 i = 0; i < len; i++)
    {
        left = qMax(left, std::fabs(dataL[i]));
        if (dataR != nullptr)
            right = qMax(right, std::fabs(dataR[i]));
    }
    if (dataR == nullptr)
        right = left;
}

void PeakMeter::update(std::atomic<float> &peak, float value)
{
    float current = peak.load(std::memory_order_relaxed);
    while (value > current && !peak.compare_exchange_weak(current, value, std::memory_order_relaxed)) {}
}
