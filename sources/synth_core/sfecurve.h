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

#ifndef SFECURVE_H
#define SFECURVE_H

#include <cstdint>
#include <string>
#include <vector>

// Custom curve of the modulators of an SFe soundfont (CURV chunk), from a source value to the output of the source, both
// from 0 to 16384
struct SfeCurve
{
    struct Point
    {
        uint16_t x;
        uint16_t y;
        bool operator==(const Point &other) const { return x == other.x && y == other.y; }
    };

    static const uint16_t MAX_VALUE = 16384;

    std::string name; // UTF-8
    std::vector<Point> points;

    // At least 2 points, whose x never decrease. The modulators using a curve that is not valid are ignored.
    bool isValid() const
    {
        if (points.size() < 2)
            return false;
        for (size_t i = 0; i < points.size(); i++)
            if (points[i].x > MAX_VALUE || points[i].y > MAX_VALUE || (i > 0 && points[i].x < points[i - 1].x))
                return false;
        return true;
    }
};

#endif // SFECURVE_H
