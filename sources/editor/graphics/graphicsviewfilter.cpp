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


#include "graphicsviewfilter.h"
#include "graphicsviewlfo.h"
#include "contextmanager.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <qmath.h>

static const double MIN_FREQUENCY = 20;
static const double MAX_FREQUENCY = 20000;
static const double MAX_LEVEL = 24;  // dB
static const double MIN_LEVEL = -60; // dB
static const double SAMPLE_RATE = 48000; // Reference rate of the synthesizer
static const double MAX_CUTOFF = 0.49 * SAMPLE_RATE; // Limit of the synthesizer (Voice::biQuadCoefficients)
static const int BOTTOM_MARGIN = 18; // Pixels for the frequencies
static const double HANDLE_RADIUS = 5;
static const double HANDLE_RADIUS_HOVERED = 7;
static const int DRAG_THRESHOLD = 3; // Pixels before an axis is used, so that a click doesn't change anything

GraphicsViewFilter::GraphicsViewFilter(QWidget * parent) : QWidget(parent),
    _withModulation(false),
    _releaseTime(2),
    _time(-1),
    _isHovered(false),
    _isEditing(false),
    _valuesEdited(false),
    _axisXActive(false),
    _axisYActive(false),
    _editX(0),
    _editY(0),
    _editStartCutoff(0),
    _editStartResonance(0)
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
    _curveColor = ContextManager::theme()->getFixedColor(ThemeManager::BLUE, true);
    _bandColor = _curveColor;
    _bandColor.setAlpha(45);
    this->setMouseTracking(true);
}

void GraphicsViewFilter::setValueRange(ValueType type, double min, double max)
{
    _valueRanges[type] = QPair<double, double>(min, max);
}

void GraphicsViewFilter::setValueText(ValueType type, QString label, QString suffix, int decimals)
{
    _valueLabels[type] = label;
    _valueSuffixes[type] = suffix;
    _valueDecimals[type] = decimals;
}

QString GraphicsViewFilter::valueToString(ValueType type, double value)
{
    return QLocale().toString(value, 'f', _valueDecimals.value(type, 1)) + _valueSuffixes.value(type);
}

void GraphicsViewFilter::clearFilters()
{
    _filters.clear();
}

void GraphicsViewFilter::addFilter(double cutoff, double resonance, bool isMain)
{
    Filter filter;
    filter.cutoff = cutoff;
    filter.resonance = resonance;
    filter.isMain = isMain;
    _filters << filter;
}

void GraphicsViewFilter::setModulation(const Modulation &modulation)
{
    _modulation = modulation;
    _withModulation = true;
}

void GraphicsViewFilter::clearModulation()
{
    _withModulation = false;
}

void GraphicsViewFilter::setReleaseTime(double releaseTime)
{
    if (releaseTime != _releaseTime)
    {
        _releaseTime = releaseTime;
        this->update();
    }
}

void GraphicsViewFilter::setTime(double time)
{
    if (time != _time)
    {
        _time = time;
        this->update();
    }
}

double GraphicsViewFilter::getResponse(double frequency, double cutoff, double resonance)
{
    // Coefficients of the synthesizer (Voice::biQuadCoefficients)
    double theta = 2. * qMin(cutoff, MAX_CUTOFF) / SAMPLE_RATE;
    double invQ = qPow(10., -0.05 * (resonance - 3.01));
    double alpha = invQ * qSin(M_PI * theta) * 0.5;
    double beta = 0.5 * (1. - alpha) / (1. + alpha);
    double gamma = (0.5 + beta) * qCos(M_PI * theta);
    double c0 = (0.5 + beta - gamma) * 0.5;
    double c1 = 2. * gamma;
    double c2 = -2. * beta;

    // H(z) = c0 (1 + 2 z^-1 + z^-2) / (1 - c1 z^-1 - c2 z^-2)
    double w = 2. * M_PI * frequency / SAMPLE_RATE;
    double numerator = c0 * (2. + 2. * qCos(w));
    double re = 1. - c1 * qCos(w) - c2 * qCos(2. * w);
    double im = c1 * qSin(w) + c2 * qSin(2. * w);
    double denominator = qSqrt(re * re + im * im);
    if (numerator <= 0 || denominator <= 0)
        return MIN_LEVEL - 10;

    // Half of the resonance is compensated by the gain of the voice
    return 20. * log10(numerator / denominator) - 0.5 * resonance;
}

double GraphicsViewFilter::getEnvelopeLevel(double time)
{
    // Modulation envelope, linear between its points as displayed in the envelope graph
    const Modulation &m = _modulation;
    double level;
    double attackStart = m.envelopeDelay;
    double holdStart = attackStart + m.envelopeAttack;
    double decayStart = holdStart + m.envelopeHold;
    double decayEnd = decayStart + m.envelopeDecay;
    double t = qMin(time, _releaseTime);
    if (t < attackStart)
        level = 0;
    else if (t < holdStart)
        level = (t - attackStart) / m.envelopeAttack;
    else if (t < decayStart)
        level = 1;
    else if (t < decayEnd)
        level = qMax(m.envelopeSustain, 1. - (t - decayStart) / m.envelopeDecay); // The slope doesn't depend on the sustain
    else
        level = m.envelopeSustain;

    // Release, with the same slope for all levels
    if (time > _releaseTime)
        level = (time - _releaseTime < m.envelopeRelease) ? qMax(0., level - (time - _releaseTime) / m.envelopeRelease) : 0;
    return level;
}

double GraphicsViewFilter::getCutoffAt(const Filter &filter, double time)
{
    if (!_withModulation || !filter.isMain || time < 0)
        return qMin(filter.cutoff, MAX_CUTOFF);
    double cents = _modulation.envelopeToCutoff * getEnvelopeLevel(time) +
                   _modulation.lfoToCutoff * GraphicsViewLfo::getLfoValue(time, _modulation.lfoDelay, _modulation.lfoFrequency);
    return qMin(filter.cutoff * qPow(2., cents / 1200.), MAX_CUTOFF);
}

void GraphicsViewFilter::getSweptRange(const Filter &filter, double &minCutoff, double &maxCutoff)
{
    // Cutoff from the beginning of the note to the end of the release, the LFO reaching its extremes once started
    minCutoff = maxCutoff = qMin(filter.cutoff, MAX_CUTOFF);
    if (!_withModulation || !filter.isMain)
        return;
    double duration = _releaseTime + _modulation.envelopeRelease;
    double lfoDepth = qAbs(_modulation.lfoToCutoff);
    double minCents = 0, maxCents = 0;
    const int count = 2000;
    for (int i = 0; i <= count; i++)
    {
        double time = duration * i / count;
        double cents = _modulation.envelopeToCutoff * getEnvelopeLevel(time);
        double depth = (time >= _modulation.lfoDelay && _modulation.lfoFrequency > 0) ? lfoDepth : 0;
        minCents = qMin(minCents, cents - depth);
        maxCents = qMax(maxCents, cents + depth);
    }
    minCutoff = qMin(filter.cutoff * qPow(2., minCents / 1200.), MAX_CUTOFF);
    maxCutoff = qMin(filter.cutoff * qPow(2., maxCents / 1200.), MAX_CUTOFF);
}

double GraphicsViewFilter::frequencyToX(double frequency)
{
    return this->width() * log(frequency / MIN_FREQUENCY) / log(MAX_FREQUENCY / MIN_FREQUENCY);
}

double GraphicsViewFilter::xToFrequency(double x)
{
    return MIN_FREQUENCY * qPow(MAX_FREQUENCY / MIN_FREQUENCY, x / qMax(1, this->width()));
}

double GraphicsViewFilter::levelToY(double level)
{
    return (MAX_LEVEL - level) / (MAX_LEVEL - MIN_LEVEL) * (this->height() - BOTTOM_MARGIN);
}

QString GraphicsViewFilter::frequencyToString(double frequency)
{
    if (frequency < 1000)
        return QLocale::system().toString(qRound(frequency)) + " " + tr("Hz", "unit for hertz");

    // 3 significant digits in kHz, without the zeros at the end
    QString text = QLocale::system().toString(frequency / 1000., 'f', frequency >= 10000 ? 1 : 2);
    QString decimalPoint = QString(QLocale::system().decimalPoint()); // QChar in Qt 5
    if (text.contains(decimalPoint))
    {
        while (text.endsWith("0"))
            text.chop(1);
        if (text.endsWith(decimalPoint))
            text.chop(decimalPoint.size());
    }
    return text + " " + tr("kHz", "unit for kilohertz");
}

void GraphicsViewFilter::paintEvent(QPaintEvent * event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int width = this->width();
    const int height = this->height();
    painter.fillRect(this->rect(), _backgroundColor);

    // Grid: frequencies
    QColor gridColor = _textColor;
    gridColor.setAlpha(40);
    QColor labelColor = _textColor;
    labelColor.setAlpha(180);
    QPen gridPen(gridColor, 1, Qt::DotLine);
    QList<double> frequencies;
    frequencies << 50 << 100 << 200 << 500 << 1000 << 2000 << 5000 << 10000;
    foreach (double frequency, frequencies)
    {
        int x = qRound(frequencyToX(frequency));
        painter.setPen(gridPen);
        painter.drawLine(x, 0, x, height - BOTTOM_MARGIN);
        if (frequency == 100 || frequency == 1000 || frequency == 10000)
        {
            painter.setPen(labelColor);
            painter.drawText(QRectF(x - 100, height - BOTTOM_MARGIN, 200, BOTTOM_MARGIN), Qt::AlignCenter,
                             frequencyToString(frequency));
        }
    }

    // Grid: levels
    for (int level = 12; level > MIN_LEVEL; level -= 12)
    {
        int y = qRound(levelToY(level));
        painter.setPen(level == 0 ? QPen(labelColor, 1) : gridPen);
        painter.drawLine(0, y, width, y);
        if (level % 24 == 0)
        {
            painter.setPen(labelColor);
            painter.drawText(QRectF(4, y - 18, 200, 16), Qt::AlignLeft | Qt::AlignBottom,
                             (level > 0 ? "+" : "") + QString::number(level) + " " + tr("dB", "unit for decibels"));
        }
    }

    // Swept frequencies of the main filter
    const Filter * mainFilter = nullptr;
    foreach (const Filter &filter, _filters)
        if (filter.isMain && mainFilter == nullptr)
            mainFilter = &filter;
    double minCutoff = 0, maxCutoff = 0;
    bool withBand = false;
    if (mainFilter != nullptr && _withModulation)
    {
        getSweptRange(*mainFilter, minCutoff, maxCutoff);
        withBand = (maxCutoff > minCutoff * 1.001);
        if (withBand)
        {
            double x1 = frequencyToX(qBound(MIN_FREQUENCY, minCutoff, MAX_FREQUENCY));
            double x2 = frequencyToX(qBound(MIN_FREQUENCY, maxCutoff, MAX_FREQUENCY));
            painter.fillRect(QRectF(x1, 0, qMax(1., x2 - x1), height - BOTTOM_MARGIN), _bandColor);
        }
    }

    // Secondary filters (several divisions selected)
    QColor secondaryColor = _curveColor;
    secondaryColor.setAlpha(140);
    foreach (const Filter &filter, _filters)
        if (!filter.isMain)
            drawResponse(&painter, filter.cutoff, filter.resonance, QPen(secondaryColor, 1));

    // Main filter: response at the extremes of the sweep, then at the time pointed or without modulation
    if (mainFilter != nullptr)
    {
        if (withBand)
        {
            QPen dashedPen(secondaryColor, 1, Qt::DashLine);
            drawResponse(&painter, minCutoff, mainFilter->resonance, dashedPen);
            drawResponse(&painter, maxCutoff, mainFilter->resonance, dashedPen);
        }

        double cutoff = getCutoffAt(*mainFilter, _time);
        drawResponse(&painter, cutoff, mainFilter->resonance, QPen(_curveColor, 2));

        // Point for editing the cutoff (horizontally) and the resonance (vertically), on the response without modulation
        // (hidden when the response at a time pointed in the graphs above is displayed)
        bool isHovered = (_isHovered || _isEditing);
        if (_isEditing || _time < 0 || !_withModulation)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(isHovered ? _curveColor.lighter(160) : _curveColor);
            double radius = isHovered ? HANDLE_RADIUS_HOVERED : HANDLE_RADIUS;
            painter.drawEllipse(getHandlePosition(), radius, radius);
        }

        if (isHovered)
        {
            // Values of the point
            QStringList labels, values;
            labels << _valueLabels.value(CUTOFF) << _valueLabels.value(RESONANCE);
            values << valueToString(CUTOFF, mainFilter->cutoff) << valueToString(RESONANCE, mainFilter->resonance);
            GraphicsViewLfo::drawLegend(&painter, this, _mousePos, labels, values);
        }
        else
        {
            // Cutoff value, and time if a time is pointed
            QString text = frequencyToString(cutoff);
            if (_time >= 0 && _withModulation)
                text = tr("At %1 s: %2").arg(QLocale::system().toString(_time, 'f', 2), text);
            else if (withBand)
                text = frequencyToString(minCutoff) + " – " + frequencyToString(maxCutoff);
            painter.setPen(labelColor);
            painter.drawText(QRectF(0, 2, width - 6, 18), Qt::AlignRight | Qt::AlignTop, text);
        }
    }
}

int GraphicsViewFilter::getMainFilter()
{
    for (int i = 0; i < _filters.count(); i++)
        if (_filters[i].isMain)
            return i;
    return -1;
}

QPointF GraphicsViewFilter::getHandlePosition()
{
    // On the response without modulation, at the cutoff
    // (kept inside the frequency axis so that it can always be grabbed, the minimal cutoff being 19.45 Hz)
    int index = getMainFilter();
    if (index == -1)
        return QPointF(-1000, -1000);
    const Filter &filter = _filters[index];
    double frequency = qBound(MIN_FREQUENCY, filter.cutoff, MAX_FREQUENCY);
    double level = qBound(MIN_LEVEL, getResponse(frequency, filter.cutoff, filter.resonance), MAX_LEVEL);
    return QPointF(frequencyToX(frequency), levelToY(level));
}

bool GraphicsViewFilter::isOnHandle(QPoint pos)
{
    QPointF center = getHandlePosition();
    return qSqrt(qPow(pos.x() - center.x(), 2) + qPow(pos.y() - center.y(), 2)) <= HANDLE_RADIUS_HOVERED + 1;
}

void GraphicsViewFilter::updateHover()
{
    bool isHovered = this->rect().contains(_mousePos) && isOnHandle(_mousePos);
    if (isHovered != _isHovered)
    {
        _isHovered = isHovered;
        this->update();
    }
    this->setCursor(_isHovered ? Qt::SizeAllCursor : Qt::ArrowCursor);
}

void GraphicsViewFilter::mousePressEvent(QMouseEvent * event)
{
    _mousePos = event->pos();
    int index = getMainFilter();
    if (_isEditing || index == -1 || event->button() != Qt::LeftButton || !isOnHandle(_mousePos))
        return;

    _isEditing = true;
    _valuesEdited = false;
    _axisXActive = _axisYActive = false;
    _editStartPos = _editLastPos = _mousePos;
    _editStartCutoff = _filters[index].cutoff;
    _editStartResonance = _filters[index].resonance;
    _editX = frequencyToX(qBound(MIN_FREQUENCY, _editStartCutoff, MAX_FREQUENCY)); // Where the point is displayed
    _editY = 0;
    this->grabKeyboard(); // For Escape
    this->update();
}

void GraphicsViewFilter::mouseMoveEvent(QMouseEvent * event)
{
    _mousePos = event->pos();
    int index = getMainFilter();
    if (!_isEditing || index == -1)
    {
        updateHover();
        return;
    }

    // Move the point, finer with shift
    double factor = (event->modifiers() & Qt::ShiftModifier) ? 0.1 : 1.0;
    _editX += factor * (_mousePos.x() - _editLastPos.x());
    _editY += factor * (_mousePos.y() - _editLastPos.y());
    _editLastPos = _mousePos;

    // An axis is used after a minimal displacement
    if (qAbs(_mousePos.x() - _editStartPos.x()) > DRAG_THRESHOLD)
        _axisXActive = true;
    if (qAbs(_mousePos.y() - _editStartPos.y()) > DRAG_THRESHOLD)
        _axisYActive = true;

    QList<int> valueTypes;
    QList<double> values;
    Filter &filter = _filters[index];
    if (_axisXActive)
    {
        QPair<double, double> range = _valueRanges.value(CUTOFF, QPair<double, double>(MIN_FREQUENCY, MAX_FREQUENCY));
        filter.cutoff = qBound(range.first, xToFrequency(_editX), range.second);
        valueTypes << CUTOFF;
        values << filter.cutoff;
    }
    if (_axisYActive)
    {
        // The peak, at the cutoff, being half of the resonance above 0 dB (minus 3 dB), the point follows the mouse
        double levelPerPixel = (MAX_LEVEL - MIN_LEVEL) / qMax(1, this->height() - BOTTOM_MARGIN);
        QPair<double, double> range = _valueRanges.value(RESONANCE, QPair<double, double>(0, 96));
        filter.resonance = qBound(range.first, _editStartResonance - 2. * _editY * levelPerPixel, range.second);
        valueTypes << RESONANCE;
        values << filter.resonance;
    }
    if (!valueTypes.isEmpty())
    {
        _valuesEdited = true;
        this->update();
        emit valuesEdited(valueTypes, values);
    }
}

void GraphicsViewFilter::mouseReleaseEvent(QMouseEvent * event)
{
    if (_isEditing && event->button() == Qt::LeftButton)
        stopEdition(false);
}

void GraphicsViewFilter::mouseDoubleClickEvent(QMouseEvent * event)
{
    // Restore the cutoff and the resonance
    if (event->button() == Qt::LeftButton && !_isEditing && getMainFilter() != -1 && isOnHandle(event->pos()))
        emit resetRequested(QList<int>() << CUTOFF << RESONANCE);
}

void GraphicsViewFilter::keyPressEvent(QKeyEvent * event)
{
    // The keyboard is grabbed during an edition
    if (_isEditing && event->key() == Qt::Key_Escape)
        stopEdition(true);
    else
        QWidget::keyPressEvent(event);
}

void GraphicsViewFilter::leaveEvent(QEvent * event)
{
    Q_UNUSED(event)
    if (!_isEditing)
    {
        _mousePos = QPoint(-1000, -1000);
        updateHover();
    }
}

void GraphicsViewFilter::stopEdition(bool isCancelled)
{
    if (!_isEditing)
        return;

    this->releaseKeyboard();
    int index = getMainFilter();
    if (isCancelled && index != -1)
    {
        _filters[index].cutoff = _editStartCutoff;
        _filters[index].resonance = _editStartResonance;
    }
    _isEditing = false;
    bool valuesEdited = _valuesEdited;
    _valuesEdited = false;
    updateHover();
    this->update();

    if (valuesEdited)
    {
        if (isCancelled)
            emit editionCancelled();
        else
            emit editionFinished();
    }
}

bool GraphicsViewFilter::abortEdition()
{
    if (!_isEditing)
        return false;

    // Stop without notification
    bool valuesEdited = _valuesEdited;
    _valuesEdited = false;
    stopEdition(true);
    return valuesEdited;
}

void GraphicsViewFilter::drawResponse(QPainter * painter, double cutoff, double resonance, QPen pen)
{
    QPolygonF polygon;
    const int width = this->width();
    for (int x = 0; x <= width; x += 2)
    {
        double frequency = MIN_FREQUENCY * qPow(MAX_FREQUENCY / MIN_FREQUENCY, static_cast<double>(x) / qMax(1, width));
        double level = qBound(MIN_LEVEL - 5, getResponse(frequency, cutoff, resonance), MAX_LEVEL + 5);
        polygon << QPointF(x, levelToY(level));
    }
    painter->save();
    painter->setClipRect(0, 0, width, this->height() - BOTTOM_MARGIN);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->drawPolyline(polygon);
    painter->restore();
}
