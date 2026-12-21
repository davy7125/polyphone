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
**             Date: 01.01.2013                                           **
***************************************************************************/


#ifndef TABLECORNERWIDGET_H
#define TABLECORNERWIDGET_H

#include <QWidget>
class QPushButton;

// Widget in the top left corner of the table: display of all rows or only the rows used,
// and a button for displaying another row
class TableCornerWidget : public QWidget
{
    Q_OBJECT

public:
    TableCornerWidget(QWidget * parent = nullptr);

    void setUsedRowsOnly(bool usedRowsOnly);
    void setAddEnabled(bool isEnabled);

    // Global position for a menu below the add button
    QPoint getAddMenuPosition();

signals:
    void usedRowsOnlyChanged(bool usedRowsOnly);
    void addClicked();

private slots:
    void onModeClicked();

private:
    QPushButton * _pushAll;
    QPushButton * _pushUsed;
    QPushButton * _pushAdd;
};

#endif // TABLECORNERWIDGET_H
