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


#ifndef GRAPHICSVIEWLFO_H
#define GRAPHICSVIEWLFO_H

#include <QWidget>
#include <QMap>
#include <QPen>
class GraphicsViewEnvelop;

// Graph of the LFOs, sharing the time axis of the envelope graph
class GraphicsViewLfo : public QWidget
{
    Q_OBJECT

public:
    // Values that can be edited with the mouse
    enum ValueType
    {
        DELAY,
        FREQUENCY
    };

    explicit GraphicsViewLfo(QWidget * parent = nullptr);

    // The navigation (zoom, scroll) is done by the envelope graph
    void setEnvelopeView(GraphicsViewEnvelop * envelopeView) { _envelopeView = envelopeView; }

    // LFOs to draw, the editable one having points for changing its delay and its frequency
    void clearLfos();
    void addLfo(double delay, double frequency, QColor color, bool isThick, bool isEditable);

    // Bounds and texts of the values edited
    void setValueRange(ValueType type, double min, double max);
    void setValueText(ValueType type, QString label, QString suffix, int decimals);

    // Stop a possible edition, without notification
    // Return true if values have been changed
    bool abortEdition();

    // Time pointed in another graph sharing the time axis (negative: none)
    void setTimeCursor(double time);

    // Value of a LFO (between -1 and 1) at a time, as computed by the synthesizer: triangle starting at 0 and rising
    static double getLfoValue(double time, double delay, double frequency);

    // Box with the values of the point hovered or dragged, in the top corner opposite to the mouse (shared with the filter graph)
    static void drawLegend(QPainter * painter, QWidget * widget, QPoint mousePos, QStringList labels, QStringList values);

public slots:
    void setDisplayedRange(double offset, double range, double tickStep, double releaseTime);

signals:
    // Time under the mouse (negative when the mouse leaves)
    void timeHovered(double time);

    // Values being changed by dragging a point
    void valuesEdited(QList<int> valueTypes, QList<double> values);
    void editionFinished();
    void editionCancelled();

    // Values to restore (double click on a point)
    void resetRequested(QList<int> valueTypes);

protected:
    void paintEvent(QPaintEvent * event) override;
    void mousePressEvent(QMouseEvent * event) override;
    void mouseMoveEvent(QMouseEvent * event) override;
    void mouseReleaseEvent(QMouseEvent * event) override;
    void mouseDoubleClickEvent(QMouseEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;
    void wheelEvent(QWheelEvent * event) override;
    void leaveEvent(QEvent * event) override;

private:
    struct Lfo
    {
        double delay;
        double frequency;
        QColor color;
        bool isThick;
        bool isEditable;
    };

    enum HandleType
    {
        HANDLE_NONE,
        HANDLE_DELAY,
        HANDLE_PERIOD
    };

    void drawLfo(QPainter * painter, const Lfo &lfo);
    void drawHandles(QPainter * painter);
    double timeToX(double time);
    int getEditableLfo();
    int getPeriodCount(const Lfo &lfo);
    double getHandleTime(HandleType handle);
    HandleType getHandleAt(QPoint pos);
    void updateHoveredHandle();
    void stopEdition(bool isCancelled);
    QString valueToString(ValueType type, double value);

    GraphicsViewEnvelop * _envelopeView;
    QList<Lfo> _lfos;
    double _offset, _range, _tickStep, _releaseTime;
    double _timeCursor;
    QColor _backgroundColor, _textColor;
    QPen _gridPen, _releaseLinePen, _zoomLinePen;

    // Navigation
    bool _isNavigating, _isZooming;
    QPoint _navigationStart, _navigationPos;

    // Point hovered or dragged
    QPoint _mousePos;
    bool _mouseInside;
    HandleType _hoveredHandle;
    HandleType _editedHandle;
    bool _valuesEdited;
    bool _axisActive;
    int _editPeriodCount; // The point of the frequency is at the end of this number of periods
    int _editStartX, _editLastX;
    double _editTime;
    double _editStartDelay, _editStartFrequency;

    // Bounds and texts of the values
    QMap<int, QPair<double, double> > _valueRanges;
    QMap<int, QString> _valueLabels;
    QMap<int, QString> _valueSuffixes;
    QMap<int, int> _valueDecimals;
};

#endif // GRAPHICSVIEWLFO_H
