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

#ifndef TOOLTIPPLACER_H
#define TOOLTIPPLACER_H

#include <QObject>
#include <QPointer>
#include <QPoint>
class QWidget;

// Placement of the tooltips with Wayland
// The position of the windows is unknown to Qt, which shows a tooltip below the pointer even if this is out of the screen.
// The compositor then moves it under the pointer, and the tooltip is hidden because the pointer is no longer above the window.
// A tooltip that doesn't fit in the window below the pointer is shown above the widget instead.
class ToolTipPlacer : public QObject
{
    Q_OBJECT

public:
    // Nothing is done if the platform is not Wayland
    ToolTipPlacer(QObject * parent);

protected:
    bool eventFilter(QObject * watched, QEvent * event) override;

private:
    void place(QWidget * toolTip);

    QPointer<QWidget> _widget; // Widget for which a tooltip is requested
    QPoint _position; // Global position of the pointer at this moment

    static const int MAX_DISTANCE; // Between the pointer and the tooltip, if the widget is high
};

#endif // TOOLTIPPLACER_H
