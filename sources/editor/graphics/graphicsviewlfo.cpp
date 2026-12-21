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


#include "graphicsviewlfo.h"
#include "graphicsviewenvelop.h"
#include "contextmanager.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <qmath.h>

static const int VERTICAL_MARGIN = 8;   // Pixels above and below the curves
static const double MIN_PERIOD_WIDTH = 6; // Under this period in pixels, a LFO is drawn as a band
static const double HANDLE_RADIUS = 5;
static const double HANDLE_RADIUS_HOVERED = 7;
static const int MIN_HANDLE_DISTANCE = 30; // Pixels between the point of the delay and the one of the frequency
static const int DRAG_THRESHOLD = 3; // Pixels before a point moves, so that a click doesn't change anything

GraphicsViewLfo::GraphicsViewLfo(QWidget * parent) : QWidget(parent),
    _envelopeView(nullptr),
    _offset(0),
    _range(4),
    _tickStep(1),
    _releaseTime(2),
    _timeCursor(-1),
    _isNavigating(false),
    _isZooming(false),
    _mouseInside(false),
    _hoveredHandle(HANDLE_NONE),
    _editedHandle(HANDLE_NONE),
    _valuesEdited(false),
    _axisActive(false),
    _editPeriodCount(1),
    _editStartX(0),
    _editLastX(0),
    _editTime(0),
    _editStartDelay(0),
    _editStartFrequency(0)
{
    // Same colors as the envelope graph
    if (ContextManager::theme()->isDark(ThemeManager::LIST_BACKGROUND, ThemeManager::LIST_TEXT))
    {
        _backgroundColor = ContextManager::theme()->getColor(ThemeManager::LIST_BACKGROUND);
        _textColor = ContextManager::theme()->getColor(ThemeManager::LIST_TEXT);
    }
    else
    {
        _backgroundColor = ContextManager::theme()->getColor(ThemeManager::LIST_TEXT);
        _textColor = ContextManager::theme()->getColor(ThemeManager::LIST_BACKGROUND);
    }
    QColor color = _textColor;
    color.setAlpha(40);
    _gridPen = QPen(color, 1, Qt::DotLine);
    color.setAlpha(180);
    _releaseLinePen = QPen(color, 1, Qt::DashLine);
    _zoomLinePen = QPen(ContextManager::theme()->getFixedColor(ThemeManager::RED, true), 1, Qt::DashLine);

    this->setMouseTracking(true);
}

void GraphicsViewLfo::clearLfos()
{
    _lfos.clear();
}

void GraphicsViewLfo::addLfo(double delay, double frequency, QColor color, bool isThick, bool isEditable)
{
    Lfo lfo;
    lfo.delay = delay;
    lfo.frequency = frequency;
    lfo.color = color;
    lfo.isThick = isThick;
    lfo.isEditable = isEditable;
    _lfos << lfo;
}

void GraphicsViewLfo::setValueRange(ValueType type, double min, double max)
{
    _valueRanges[type] = QPair<double, double>(min, max);
}

void GraphicsViewLfo::setValueText(ValueType type, QString label, QString suffix, int decimals)
{
    _valueLabels[type] = label;
    _valueSuffixes[type] = suffix;
    _valueDecimals[type] = decimals;
}

void GraphicsViewLfo::setTimeCursor(double time)
{
    if (time != _timeCursor)
    {
        _timeCursor = time;
        this->update();
    }
}

void GraphicsViewLfo::setDisplayedRange(double offset, double range, double tickStep, double releaseTime)
{
    _offset = offset;
    _range = range > 0 ? range : 1;
    _tickStep = tickStep > 0 ? tickStep : 1;
    _releaseTime = releaseTime;
    this->update();
}

double GraphicsViewLfo::getLfoValue(double time, double delay, double frequency)
{
    if (time < delay || frequency <= 0)
        return 0;
    double phase = (time - delay) * frequency;
    phase -= std::floor(phase);
    if (phase < 0.25)
        return 4 * phase;
    if (phase < 0.75)
        return 2 - 4 * phase;
    return 4 * phase - 4;
}

double GraphicsViewLfo::timeToX(double time)
{
    return (time - _offset) / _range * this->width();
}

void GraphicsViewLfo::paintEvent(QPaintEvent * event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int width = this->width();
    const int height = this->height();
    painter.fillRect(this->rect(), _backgroundColor);

    // Grid: same vertical lines as in the envelope graph, and the level 0
    painter.setPen(_gridPen);
    for (int i = qFloor(_offset / _tickStep); i < (_offset + _range) / _tickStep + 1; i++)
    {
        int pos = qRound(timeToX(_tickStep * i));
        painter.drawLine(pos, 0, pos, height);
    }
    painter.drawLine(0, height / 2, width, height / 2);

    // LFOs, the thick ones above
    foreach (Lfo lfo, _lfos)
        if (!lfo.isThick)
            drawLfo(&painter, lfo);
    foreach (Lfo lfo, _lfos)
        if (lfo.isThick)
            drawLfo(&painter, lfo);

    // Release line
    painter.setPen(_releaseLinePen);
    int posRelease = qRound(timeToX(_releaseTime));
    painter.drawLine(posRelease, 0, posRelease, height);

    // Time pointed
    if (_timeCursor >= 0)
    {
        QColor cursorColor = _textColor;
        cursorColor.setAlpha(110);
        painter.setPen(QPen(cursorColor, 1));
        int posCursor = qRound(timeToX(_timeCursor));
        painter.drawLine(posCursor, 0, posCursor, height);
    }

    // Zoom line, horizontal since only the horizontal axis is zoomed
    if (_isNavigating && _isZooming && _navigationPos.x() != _navigationStart.x())
    {
        painter.setPen(_zoomLinePen);
        painter.drawLine(_navigationStart.x(), _navigationStart.y(), _navigationPos.x(), _navigationStart.y());
    }

    // Points of the editable LFO and values of the point hovered or dragged
    drawHandles(&painter);
    int index = getEditableLfo();
    HandleType handle = (_editedHandle != HANDLE_NONE) ? _editedHandle : _hoveredHandle;
    if (index != -1 && handle != HANDLE_NONE && (_editedHandle != HANDLE_NONE || _mouseInside))
    {
        QStringList labels, values;
        if (handle == HANDLE_DELAY)
        {
            labels << _valueLabels.value(DELAY);
            values << valueToString(DELAY, _lfos[index].delay);
        }
        else
        {
            labels << _valueLabels.value(FREQUENCY) << tr("Period");
            values << valueToString(FREQUENCY, _lfos[index].frequency);
            values << QLocale().toString(1. / _lfos[index].frequency, 'f', 3) + _valueSuffixes.value(DELAY);
        }
        drawLegend(&painter, this, _mousePos, labels, values);
    }
}

void GraphicsViewLfo::drawHandles(QPainter * painter)
{
    int index = getEditableLfo();
    if (index == -1)
        return;

    painter->setPen(Qt::NoPen);
    QList<HandleType> handles;
    handles << HANDLE_DELAY << HANDLE_PERIOD;
    foreach (HandleType handle, handles)
    {
        bool isHovered = (handle == _hoveredHandle || handle == _editedHandle);
        painter->setBrush(isHovered ? _lfos[index].color.lighter(160) : _lfos[index].color);
        double radius = isHovered ? HANDLE_RADIUS_HOVERED : HANDLE_RADIUS;
        painter->drawEllipse(QPointF(timeToX(getHandleTime(handle)), 0.5 * this->height()), radius, radius);
    }
}

void GraphicsViewLfo::drawLegend(QPainter * painter, QWidget * widget, QPoint mousePos, QStringList labels, QStringList values)
{
    // Size
    const int border = 5;
    QFont font(widget->font().family(), 8);
    QFontMetrics fm(font);
    int labelWidth = 0, valueWidth = 0;
    for (int i = 0; i < labels.count(); i++)
    {
        labelWidth = qMax(labelWidth, fm.horizontalAdvance(labels[i]));
        valueWidth = qMax(valueWidth, fm.horizontalAdvance(values[i]));
    }
    int width = labelWidth + 2 * border + valueWidth + 2 * border;
    int height = static_cast<int>(labels.count()) * fm.height() + 2 * border;

    // In the top corner opposite to the mouse, as in the envelope graph
    int x = (mousePos.x() < widget->width() / 2) ? widget->width() - width - 5 : 5;
    QColor color = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND);
    painter->setPen(QPen(color, 1, Qt::SolidLine));
    color.setAlpha(200);
    painter->setBrush(color);
    painter->drawRect(QRect(x, 5, width, height));

    painter->setPen(ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT));
    painter->setFont(font);
    for (int i = 0; i < labels.count(); i++)
    {
        QRect lineRect(x + border, 5 + border + i * fm.height(), width - 2 * border, fm.height());
        painter->drawText(lineRect, Qt::AlignLeft | Qt::AlignVCenter, labels[i]);
        painter->drawText(lineRect, Qt::AlignRight | Qt::AlignVCenter, values[i]);
    }
}

QString GraphicsViewLfo::valueToString(ValueType type, double value)
{
    return QLocale().toString(value, 'f', _valueDecimals.value(type, 3)) + _valueSuffixes.value(type);
}

int GraphicsViewLfo::getEditableLfo()
{
    for (int i = 0; i < _lfos.count(); i++)
        if (_lfos[i].isEditable && _lfos[i].frequency > 0)
            return i;
    return -1;
}

int GraphicsViewLfo::getPeriodCount(const Lfo &lfo)
{
    // Kept during an edition, otherwise as few periods as possible while being far enough from the point of the delay
    if (_editedHandle != HANDLE_NONE)
        return _editPeriodCount;
    double periodWidth = this->width() / (_range * lfo.frequency);
    return qMax(1, qCeil(MIN_HANDLE_DISTANCE / qMax(0.001, periodWidth)));
}

double GraphicsViewLfo::getHandleTime(HandleType handle)
{
    int index = getEditableLfo();
    if (index == -1 || handle == HANDLE_NONE)
        return -1;
    const Lfo &lfo = _lfos[index];
    if (handle == HANDLE_DELAY)
        return lfo.delay;
    return lfo.delay + getPeriodCount(lfo) / lfo.frequency;
}

GraphicsViewLfo::HandleType GraphicsViewLfo::getHandleAt(QPoint pos)
{
    if (getEditableLfo() == -1)
        return HANDLE_NONE;

    // Closest point within the radius of a hovered point
    HandleType result = HANDLE_NONE;
    double bestDistance = HANDLE_RADIUS_HOVERED + 1;
    QList<HandleType> handles;
    handles << HANDLE_DELAY << HANDLE_PERIOD;
    foreach (HandleType handle, handles)
    {
        QPointF center(timeToX(getHandleTime(handle)), 0.5 * this->height());
        double distance = qSqrt(qPow(pos.x() - center.x(), 2) + qPow(pos.y() - center.y(), 2));
        if (distance < bestDistance)
        {
            bestDistance = distance;
            result = handle;
        }
    }
    return result;
}

void GraphicsViewLfo::updateHoveredHandle()
{
    HandleType handle = _mouseInside ? getHandleAt(_mousePos) : HANDLE_NONE;
    if (handle != _hoveredHandle)
    {
        _hoveredHandle = handle;
        this->update();
    }
    this->setCursor(_hoveredHandle == HANDLE_NONE ? Qt::ArrowCursor : Qt::SizeHorCursor);
}

void GraphicsViewLfo::drawLfo(QPainter * painter, const Lfo &lfo)
{
    const double middle = 0.5 * this->height();
    const double amplitude = qMax(1., middle - VERTICAL_MARGIN);
    double start = qMax(0., _offset);
    double end = _offset + _range;
    if (end <= start)
        return;

    QPen pen(lfo.color, lfo.isThick ? 2 : 1);
    pen.setJoinStyle(Qt::RoundJoin);
    QColor bandColor = lfo.color;
    bandColor.setAlpha(lfo.isThick ? 90 : 45);

    // Flat during the delay
    double delayEnd = qMin(lfo.delay, end);
    QPolygonF polygon;
    if (delayEnd > start)
        polygon << QPointF(timeToX(start), middle) << QPointF(timeToX(delayEnd), middle);
    if (lfo.delay >= end || lfo.frequency <= 0)
    {
        if (lfo.frequency <= 0 && start < end)
            polygon << QPointF(timeToX(start), middle) << QPointF(timeToX(end), middle);
        painter->setPen(pen);
        painter->drawPolyline(polygon);
        return;
    }

    double periodWidth = this->width() / (_range * lfo.frequency);
    if (periodWidth < MIN_PERIOD_WIDTH)
    {
        // Too many periods: a band between the extreme values
        painter->setPen(pen);
        painter->drawPolyline(polygon);
        double bandStart = timeToX(qMax(start, lfo.delay));
        painter->fillRect(QRectF(bandStart, middle - amplitude, timeToX(end) - bandStart, 2 * amplitude), bandColor);
        return;
    }

    // The triangle is linear between its vertices, every quarter of period from the end of the delay
    double quarter = 0.25 / lfo.frequency;
    int firstVertex = qMax(0, qFloor((qMax(start, lfo.delay) - lfo.delay) / quarter));
    int lastVertex = qCeil((end - lfo.delay) / quarter);
    for (int i = firstVertex; i <= lastVertex; i++)
    {
        double time = lfo.delay + i * quarter;
        double value = (i % 2 == 0) ? 0 : ((i % 4 == 1) ? 1 : -1);
        if (i == firstVertex && time < start)
        {
            // First vertex before the visible part: interpolated at the beginning
            time = start;
            value = getLfoValue(time, lfo.delay, lfo.frequency);
        }
        polygon << QPointF(timeToX(time), middle - value * amplitude);
    }
    painter->setPen(pen);
    painter->drawPolyline(polygon);
}

void GraphicsViewLfo::mousePressEvent(QMouseEvent * event)
{
    if (_envelopeView == nullptr || _isNavigating || _editedHandle != HANDLE_NONE)
        return;

    // Drag a point
    _mousePos = event->pos();
    _mouseInside = true;
    HandleType handle = getHandleAt(_mousePos);
    if (event->button() == Qt::LeftButton && handle != HANDLE_NONE)
    {
        const Lfo &lfo = _lfos[getEditableLfo()];
        _editPeriodCount = getPeriodCount(lfo);
        _editedHandle = _hoveredHandle = handle;
        _valuesEdited = false;
        _axisActive = false;
        _editStartX = _editLastX = _mousePos.x();
        _editTime = getHandleTime(handle);
        _editStartDelay = lfo.delay;
        _editStartFrequency = lfo.frequency;
        this->grabKeyboard(); // For Escape
        this->update();
        return;
    }

    if (event->button() == Qt::LeftButton || event->button() == Qt::RightButton)
    {
        _isNavigating = true;
        _isZooming = (event->button() == Qt::RightButton);
        _navigationStart = _navigationPos = event->pos();
        _envelopeView->startNavigation(event->pos().x(), _isZooming);
    }
}

void GraphicsViewLfo::mouseMoveEvent(QMouseEvent * event)
{
    _mousePos = event->pos();
    _mouseInside = this->rect().contains(_mousePos);
    if (_editedHandle != HANDLE_NONE)
    {
        // Move the point horizontally, finer with shift
        double factor = (event->modifiers() & Qt::ShiftModifier) ? 0.1 : 1.0;
        _editTime += factor * (_mousePos.x() - _editLastX) * _range / qMax(1, this->width());
        _editLastX = _mousePos.x();
        if (qAbs(_mousePos.x() - _editStartX) > DRAG_THRESHOLD)
            _axisActive = true;
        if (_axisActive)
        {
            Lfo &lfo = _lfos[getEditableLfo()];
            QList<int> valueTypes;
            QList<double> values;
            if (_editedHandle == HANDLE_DELAY)
            {
                QPair<double, double> range = _valueRanges.value(DELAY, QPair<double, double>(0, 100));
                lfo.delay = qBound(range.first, _editTime, range.second);
                valueTypes << DELAY;
                values << lfo.delay;
            }
            else
            {
                // The periods before the point are stretched
                QPair<double, double> range = _valueRanges.value(FREQUENCY, QPair<double, double>(0.001, 100));
                double period = (_editTime - lfo.delay) / _editPeriodCount;
                lfo.frequency = (period > 0) ? qBound(range.first, 1. / period, range.second) : range.second;
                valueTypes << FREQUENCY;
                values << lfo.frequency;
            }
            _valuesEdited = true;
            this->update();
            emit valuesEdited(valueTypes, values);
        }
    }
    else if (_isNavigating)
    {
        this->setCursor(Qt::ClosedHandCursor);
        _navigationPos = event->pos();
        _envelopeView->navigate(event->pos().x());
    }
    else
        updateHoveredHandle();

    // Time pointed
    double time = this->rect().contains(event->pos()) ? qMax(0., _offset + _range * event->pos().x() / qMax(1, this->width())) : -1;
    setTimeCursor(time);
    emit timeHovered(time);
}

void GraphicsViewLfo::mouseReleaseEvent(QMouseEvent * event)
{
    if (_editedHandle != HANDLE_NONE)
    {
        if (event->button() == Qt::LeftButton)
            stopEdition(false);
    }
    else if (_isNavigating)
    {
        _isNavigating = false;
        _envelopeView->stopNavigation();
        this->setCursor(Qt::ArrowCursor);
        this->update();
    }
}

void GraphicsViewLfo::mouseDoubleClickEvent(QMouseEvent * event)
{
    // Restore the value changed by the point
    if (event->button() != Qt::LeftButton || _editedHandle != HANDLE_NONE)
        return;
    HandleType handle = getHandleAt(event->pos());
    if (handle != HANDLE_NONE)
        emit resetRequested(QList<int>() << (handle == HANDLE_DELAY ? DELAY : FREQUENCY));
}

void GraphicsViewLfo::keyPressEvent(QKeyEvent * event)
{
    // The keyboard is grabbed during an edition
    if (_editedHandle != HANDLE_NONE && event->key() == Qt::Key_Escape)
        stopEdition(true);
    else
        QWidget::keyPressEvent(event);
}

void GraphicsViewLfo::stopEdition(bool isCancelled)
{
    if (_editedHandle == HANDLE_NONE)
        return;

    this->releaseKeyboard();
    int index = getEditableLfo();
    if (isCancelled && index != -1)
    {
        _lfos[index].delay = _editStartDelay;
        _lfos[index].frequency = _editStartFrequency;
    }
    _editedHandle = HANDLE_NONE;
    bool valuesEdited = _valuesEdited;
    _valuesEdited = false;
    updateHoveredHandle();
    this->update();

    if (valuesEdited)
    {
        if (isCancelled)
            emit editionCancelled();
        else
            emit editionFinished();
    }
}

bool GraphicsViewLfo::abortEdition()
{
    if (_editedHandle == HANDLE_NONE)
        return false;

    // Stop without notification
    bool valuesEdited = _valuesEdited;
    _valuesEdited = false;
    stopEdition(true);
    return valuesEdited;
}

void GraphicsViewLfo::wheelEvent(QWheelEvent * event)
{
    if (_envelopeView != nullptr && !_isNavigating)
        _envelopeView->scrollFromWheel(event);
}

void GraphicsViewLfo::leaveEvent(QEvent * event)
{
    Q_UNUSED(event)
    _mouseInside = false;
    if (_editedHandle == HANDLE_NONE)
        updateHoveredHandle();
    setTimeCursor(-1);
    emit timeHovered(-1);
}
