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

#include "modulatorcombocurve.h"
#include "contextmanager.h"
#include "soundfontmanager.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QScreen>
#include <QGuiApplication>

static const QChar unicodeArrow[] = { QChar(0xfeff), QChar(0x279c) };
const QString ModulatorComboCurve::s_rightArrow = " " + QString::fromRawData(unicodeArrow, 2) + " ";

// Dimensions of the popup
static const int MARGIN = 8;
static const int CELL_WIDTH = 52;
static const int CELL_HEIGHT = 42;
static const int SPACING = 4;
static const int GROUP_SPACING = 10; // Between the unipolar and bipolar columns
static const int NAME_SPACING = 10;

ModulatorCurvePopup::ModulatorCurvePopup(QWidget * parent, QList<ModulatorCurveRow> rows, int currentRow, int currentColumn) :
    QFrame(parent, Qt::Popup),
    _rows(rows),
    _currentRow(currentRow),
    _currentColumn(currentColumn),
    _focusRow(currentRow),
    _focusColumn(currentColumn),
    _isPressed(false)
{
    this->setAttribute(Qt::WA_DeleteOnClose);
    this->setMouseTracking(true);
    this->setFocusPolicy(Qt::StrongFocus);

    // Header: polarity and direction of the columns
    _smallFont = this->font();
    _smallFont.setPointSizeF(_smallFont.pointSizeF() * 0.85);
    QFontMetrics smallFm(_smallFont);
    _headerHeight = 2 * smallFm.height() + SPACING;

    // Names of the rows
    QFontMetrics fm(this->font());
    _nameWidth = 0;
    foreach (ModulatorCurveRow row, _rows)
        _nameWidth = qMax(_nameWidth, fm.horizontalAdvance(row.name));

    this->resize(this->sizeHint());
}

QSize ModulatorCurvePopup::sizeHint() const
{
    return QSize(2 * MARGIN + 4 * CELL_WIDTH + 2 * SPACING + GROUP_SPACING + NAME_SPACING + _nameWidth,
                 2 * MARGIN + _headerHeight + _rows.count() * CELL_HEIGHT + (_rows.count() - 1) * SPACING);
}

QRect ModulatorCurvePopup::getCellRect(int row, int column) const
{
    return QRect(MARGIN + column * (CELL_WIDTH + SPACING) + (column >= 2 ? GROUP_SPACING - SPACING : 0),
                 MARGIN + _headerHeight + row * (CELL_HEIGHT + SPACING),
                 CELL_WIDTH, CELL_HEIGHT);
}

bool ModulatorCurvePopup::getCellAt(QPoint pos, int &row, int &column) const
{
    for (row = 0; row < _rows.count(); row++)
        for (column = 0; column < 4; column++)
            if (getCellRect(row, column).contains(pos))
                return true;
    return false;
}

void ModulatorCurvePopup::paintEvent(QPaintEvent * event)
{
    Q_UNUSED(event)
    ThemeManager * theme = ContextManager::theme();
    QColor background = theme->getColor(ThemeManager::LIST_BACKGROUND);
    QColor text = theme->getColor(ThemeManager::LIST_TEXT);
    QColor highlight = theme->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND);
    QColor secondaryText = ThemeManager::mix(text, background, 0.4);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Background and border
    painter.fillRect(this->rect(), background);
    painter.setPen(theme->getColor(ThemeManager::BORDER));
    painter.drawRect(QRectF(0.5, 0.5, this->width() - 1, this->height() - 1));

    // Header
    painter.setFont(_smallFont);
    QFontMetrics smallFm(_smallFont);
    painter.setPen(secondaryText);
    const QString groups[2] = { tr("Unipolar"), tr("Bipolar") };
    const QString arrow = " " + QString::fromRawData(unicodeArrow, 2) + " ";
    const QString directions[4] = { "0" + arrow + "1", "1" + arrow + "0", "-1" + arrow + "1", "1" + arrow + "-1" };
    for (int group = 0; group < 2; group++)
    {
        QRect first = getCellRect(0, 2 * group);
        QRect second = getCellRect(0, 2 * group + 1);
        painter.drawText(QRect(first.left(), MARGIN, second.right() - first.left(), smallFm.height()),
                         Qt::AlignCenter, groups[group]);
    }
    for (int column = 0; column < 4; column++)
    {
        QRect cell = getCellRect(0, column);
        painter.drawText(QRect(cell.left() - SPACING, MARGIN + smallFm.height(), cell.width() + 2 * SPACING, smallFm.height()),
                         Qt::AlignCenter, directions[column]);
    }

    // Rows
    painter.setFont(this->font());
    for (int row = 0; row < _rows.count(); row++)
    {
        for (int column = 0; column < 4; column++)
        {
            QRectF cell = QRectF(getCellRect(row, column)).adjusted(0.5, 0.5, -0.5, -0.5);
            bool isCurrent = (row == _currentRow && column == _currentColumn);
            bool isFocused = (row == _focusRow && column == _focusColumn);
            if (isCurrent || isFocused)
            {
                painter.setPen(isCurrent ? QPen(highlight, 2) : Qt::NoPen);
                painter.setBrush(ThemeManager::mix(background, highlight, isCurrent ? 0.25 : 0.12));
                painter.drawRoundedRect(cell.adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
            }
            ModulatorComboCurve::drawCurve(painter, cell.adjusted(7, 5, -7, -5), _rows[row].type, column % 2 == 1,
                                           column >= 2, secondaryText, highlight, true);
        }

        QRect lastCell = getCellRect(row, 3);
        painter.setPen(row == _focusRow ? text : secondaryText);
        painter.drawText(QRect(lastCell.right() + NAME_SPACING, lastCell.top(), _nameWidth + 1, lastCell.height()),
                         Qt::AlignLeft | Qt::AlignVCenter, _rows[row].name);
    }
}

void ModulatorCurvePopup::mouseMoveEvent(QMouseEvent * event)
{
    int row, column;
    if (getCellAt(event->pos(), row, column) && (row != _focusRow || column != _focusColumn))
    {
        _focusRow = row;
        _focusColumn = column;
        this->update();
    }
}

void ModulatorCurvePopup::mousePressEvent(QMouseEvent * event)
{
    if (!this->rect().contains(event->pos()))
    {
        // Click outside: a click on the combobox closes the popup without opening it again
        QWidget * combobox = this->parentWidget();
        if (combobox != nullptr && combobox->rect().contains(combobox->mapFromGlobal(this->mapToGlobal(event->pos()))))
            this->setAttribute(Qt::WA_NoMouseReplay);
        this->close();
        return;
    }
    _isPressed = true;
}

void ModulatorCurvePopup::mouseReleaseEvent(QMouseEvent * event)
{
    // Only a click started in the popup selects a curve (the click opening the popup ends outside)
    int row, column;
    if (_isPressed && getCellAt(event->pos(), row, column))
        select(row, column);
    _isPressed = false;
}

void ModulatorCurvePopup::keyPressEvent(QKeyEvent * event)
{
    switch (event->key())
    {
    case Qt::Key_Left:
        _focusColumn = qMax(0, _focusColumn - 1);
        break;
    case Qt::Key_Right:
        _focusColumn = qMin(3, _focusColumn + 1);
        break;
    case Qt::Key_Up:
        _focusRow = qMax(0, _focusRow - 1);
        break;
    case Qt::Key_Down:
        _focusRow = qMin(_rows.count() - 1, _focusRow + 1);
        break;
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space:
        select(_focusRow, _focusColumn);
        return;
    case Qt::Key_Escape:
        this->close();
        return;
    default:
        QFrame::keyPressEvent(event);
        return;
    }
    this->update();
}

void ModulatorCurvePopup::leaveEvent(QEvent * event)
{
    // The focus goes back to the current curve
    _focusRow = _currentRow;
    _focusColumn = _currentColumn;
    this->update();
    QFrame::leaveEvent(event);
}

void ModulatorCurvePopup::select(int row, int column)
{
    // Closed first (deletion delayed), the combobox possibly being rebuilt by the selection
    this->close();
    emit curveSelected(row, column);
}

ModulatorComboCurve::ModulatorComboCurve(QWidget* parent) : QComboBox(parent),
    _source1(true),
    _type(0),
    _isBipolar(false),
    _isDescending(false)
{
    // A single item displaying the current curve
    this->addItem("");
}

QList<ModulatorCurveRow> ModulatorComboCurve::getRows()
{
    QList<ModulatorCurveRow> rows;
    rows << ModulatorCurveRow { 0, tr("Linear") }
         << ModulatorCurveRow { 1, tr("Concave") }
         << ModulatorCurveRow { 2, tr("Convex") }
         << ModulatorCurveRow { 3, tr("Switch") };
    return rows;
}

void ModulatorComboCurve::initialize(EltID id, bool source1)
{
    _id = id;
    _source1 = source1;

    loadValue();
}

void ModulatorComboCurve::initialize(SFModulator mod)
{
    _id.typeElement = elementUnknown;

    _isBipolar = mod.isBipolar;
    _isDescending = mod.isDescending;
    _type = mod.Type;
    updateIcon();
}

void ModulatorComboCurve::loadValue()
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    SFModulator mod = sm->get(_id, _source1 ? champ_sfModSrcOper : champ_sfModAmtSrcOper).sfModValue;

    _isBipolar = mod.isBipolar;
    _isDescending = mod.isDescending;
    _type = mod.Type;
    updateIcon();
}

void ModulatorComboCurve::updateIcon()
{
    QSize size = this->iconSize();
    qreal ratio = this->devicePixelRatioF();
    QPixmap pixmap(size * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    ThemeManager * theme = ContextManager::theme();
    drawCurve(painter, QRectF(1, 1, size.width() - 2, size.height() - 2), _type, _isDescending, _isBipolar,
              theme->getColor(ThemeManager::LIST_TEXT), theme->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND), false);
    painter.end();

    this->setItemIcon(0, QIcon(pixmap));
}

void ModulatorComboCurve::showPopup()
{
    if (_popup != nullptr)
        return;

    // Current curve
    QList<ModulatorCurveRow> rows = getRows();
    int currentRow = -1;
    for (int i = 0; i < rows.count(); i++)
        if (rows[i].type == _type)
            currentRow = i;
    int currentColumn = (_isDescending ? 1 : 0) + (_isBipolar ? 2 : 0);

    _popup = new ModulatorCurvePopup(this, rows, currentRow, currentColumn);
    connect(_popup, SIGNAL(curveSelected(int,int)), this, SLOT(onCurveSelected(int,int)));

    // Under the combobox, or above if there is not enough space below
    // With Wayland, the position of a window on the screen is unknown to the application: the popup is only placed
    // relatively to the combobox, the compositor keeping it within the screen
    QPoint position = this->mapToGlobal(QPoint(0, this->height()));
    if (!QGuiApplication::platformName().startsWith("wayland") && this->screen() != nullptr)
    {
        QRect area = this->screen()->availableGeometry();
        if (position.y() + _popup->height() > area.bottom())
            position.setY(this->mapToGlobal(QPoint(0, 0)).y() - _popup->height());
        position.setX(qMax(area.left(), qMin(position.x(), area.right() - _popup->width())));
    }
    _popup->move(position);
    _popup->show();
    _popup->setFocus();
}

void ModulatorComboCurve::hidePopup()
{
    if (_popup != nullptr)
        _popup->close();
}

void ModulatorComboCurve::onCurveSelected(int row, int column)
{
    QList<ModulatorCurveRow> rows = getRows();
    if (row < 0 || row >= rows.count())
        return;

    _isDescending = (column % 2 > 0);
    _isBipolar = (column / 2 > 0);
    _type = rows[row].type;
    updateIcon();

    if (_id.typeElement == elementUnknown)
        return;

    // Compare with the old value
    SoundfontManager * sm = SoundfontManager::getInstance();
    AttributeValue val;
    val.sfModValue = sm->get(_id, _source1 ? champ_sfModSrcOper : champ_sfModAmtSrcOper).sfModValue;
    if (val.sfModValue.isDescending != _isDescending || val.sfModValue.isBipolar != _isBipolar || val.sfModValue.Type != _type)
    {
        val.sfModValue.isDescending = _isDescending;
        val.sfModValue.isBipolar = _isBipolar;
        val.sfModValue.Type = _type;

        sm->set(_id, _source1 ? champ_sfModSrcOper : champ_sfModAmtSrcOper, val);
        sm->endEditing("modulatorEditor");
    }
}

void ModulatorComboCurve::drawCurve(QPainter &painter, QRectF rect, quint8 type, bool isDescending, bool isBipolar,
                                    QColor axisColor, QColor curveColor, bool withArrows)
{
    painter.save();

    // Axes: crossing at the center for a bipolar curve, at the bottom left corner otherwise
    double xAxis = isBipolar ? rect.center().y() : rect.bottom();
    double yAxis = isBipolar ? rect.center().x() : rect.left();
    double arrow = withArrows ? qMin(rect.width(), rect.height()) / 10 : 0;
    painter.setPen(QPen(axisColor, withArrows ? 1.2 : 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    QPainterPath axes;
    axes.moveTo(rect.left(), xAxis);
    axes.lineTo(rect.right(), xAxis);
    axes.moveTo(yAxis, rect.bottom());
    axes.lineTo(yAxis, rect.top());
    if (withArrows)
    {
        axes.moveTo(rect.right() - arrow, xAxis - arrow);
        axes.lineTo(rect.right(), xAxis);
        axes.lineTo(rect.right() - arrow, xAxis + arrow);
        axes.moveTo(yAxis - arrow, rect.top() + arrow);
        axes.lineTo(yAxis, rect.top());
        axes.lineTo(yAxis + arrow, rect.top() + arrow);
    }
    painter.drawPath(axes);

    // Curve computed like in the synthesizer, within the arrows
    SFModulator mod(GC_noController, static_cast<ModType>(type), isDescending, isBipolar);
    QRectF curveRect = rect.adjusted(isBipolar ? arrow : 0, 1.5 * arrow, -1.5 * arrow, 0);
    QPolygonF points;
    for (int i = 0; i <= 128; i++)
    {
        double value = mod.applyShape(i);
        if (!isBipolar)
            value = 2 * value - 1;
        points << QPointF(curveRect.left() + curveRect.width() * i / 128,
                          curveRect.center().y() - value * curveRect.height() / 2);
    }
    painter.setPen(QPen(curveColor, withArrows ? 2.0 : 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPolyline(points);

    painter.restore();
}

QString ModulatorComboCurve::getEvolution()
{
    QString result = "";
    if (_isDescending)
        result = _isBipolar ? "1" + s_rightArrow + "-1" : "1" + s_rightArrow + "0";
    else
        result = _isBipolar ? "-1" + s_rightArrow + "1" : "0" + s_rightArrow + "1";
    return result;
}
