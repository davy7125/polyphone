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

#include "tooltipplacer.h"
#include <QApplication>
#include <QHelpEvent>
#include <QWidget>

const int ToolTipPlacer::MAX_DISTANCE = 30;

ToolTipPlacer::ToolTipPlacer(QObject * parent) : QObject(parent)
{
    if (QGuiApplication::platformName().startsWith("wayland"))
        qApp->installEventFilter(this);
}

bool ToolTipPlacer::eventFilter(QObject * watched, QEvent * event)
{
    if (event->type() == QEvent::ToolTip)
    {
        // The event goes from a widget to its parents until one of them displays a tooltip
        QWidget * widget = qobject_cast<QWidget *>(watched);
        if (widget != nullptr)
        {
            _widget = widget;
            _position = static_cast<QHelpEvent *>(event)->globalPos();
        }
    }
    else if (event->type() == QEvent::Show || event->type() == QEvent::Move)
    {
        // Before being displayed or when it is reused for another text, but not when it is moved by the compositor
        if (!event->spontaneous() && watched->inherits("QTipLabel"))
            place(static_cast<QWidget *>(watched));
    }

    return false;
}

void ToolTipPlacer::place(QWidget * toolTip)
{
    if (_widget.isNull() || _widget == toolTip)
        return;

    // Is there enough room below the pointer?
    QWidget * window = _widget->window();
    QRect windowRect(window->mapToGlobal(QPoint(0, 0)), window->size());
    if (toolTip->y() > _position.y() && toolTip->geometry().bottom() <= windowRect.bottom())
        return;

    // Otherwise above the widget
    int y = qMax(_widget->mapToGlobal(QPoint(0, 0)).y(), _position.y() - MAX_DISTANCE) - toolTip->height() - 2;
    if (y < windowRect.top())
        return;
    int x = qMax(windowRect.left(), qMin(toolTip->x(), windowRect.right() - toolTip->width()));
    toolTip->move(x, y);
}
