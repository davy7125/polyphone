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

#ifndef MODULATORCOMBOCURVE_H
#define MODULATORCOMBOCURVE_H

#include <QComboBox>
#include <QFrame>
#include <QPointer>
#include "basetypes.h"

// Curve that can be chosen for a source of a modulator: one row of the popup, declined in 4 columns (direction and
// polarity). Curves drawn in a soundfont will be added as new rows, after a separator.
struct ModulatorCurveRow
{
    quint8 type;
    QString name;
};

// Popup listing the curves with their name, the current one being framed
class ModulatorCurvePopup : public QFrame
{
    Q_OBJECT

public:
    ModulatorCurvePopup(QWidget * parent, QList<ModulatorCurveRow> rows, int currentRow, int currentColumn);
    QSize sizeHint() const override;

signals:
    // Column: (descending ? 1 : 0) + (bipolar ? 2 : 0)
    void curveSelected(int row, int column);

protected:
    void paintEvent(QPaintEvent * event) override;
    void mouseMoveEvent(QMouseEvent * event) override;
    void mousePressEvent(QMouseEvent * event) override;
    void mouseReleaseEvent(QMouseEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;
    void leaveEvent(QEvent * event) override;

private:
    QRect getCellRect(int row, int column) const;
    bool getCellAt(QPoint pos, int &row, int &column) const;
    void select(int row, int column);

    QList<ModulatorCurveRow> _rows;
    int _currentRow, _currentColumn;
    int _focusRow, _focusColumn;
    bool _isPressed;
    QFont _smallFont;
    int _headerHeight;
    int _nameWidth;
};

// Combobox displaying the curve of a source of a modulator, opening a grid of curves
class ModulatorComboCurve : public QComboBox
{
    Q_OBJECT

public:
    explicit ModulatorComboCurve(QWidget* parent = nullptr);

    void initialize(EltID id, bool source1);
    void initialize(SFModulator mod);
    void loadValue();

    void showPopup() override;
    void hidePopup() override;

    // Get information about the evolution
    QString getEvolution();
    bool isBipolar() { return _isBipolar; }
    bool isDescending() { return _isDescending; }
    quint8 getType() { return _type; }

    // Draw a curve with its axes in a rectangle (axes crossing at the center if the curve is bipolar)
    static void drawCurve(QPainter &painter, QRectF rect, quint8 type, bool isDescending, bool isBipolar,
                          QColor axisColor, QColor curveColor, bool withArrows);

private slots:
    void onCurveSelected(int row, int column);

private:
    QList<ModulatorCurveRow> getRows();
    void updateIcon();

    EltID _id;
    bool _source1;
    quint8 _type;
    bool _isBipolar;
    bool _isDescending;
    QPointer<ModulatorCurvePopup> _popup;

    static const QString s_rightArrow;
};

#endif // MODULATORCOMBOCURVE_H
