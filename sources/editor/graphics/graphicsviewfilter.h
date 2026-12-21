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


#ifndef GRAPHICSVIEWFILTER_H
#define GRAPHICSVIEWFILTER_H

#include <QWidget>
#include <QMap>

// Graph of the low-pass filter response, possibly at a given time of the note
class GraphicsViewFilter : public QWidget
{
    Q_OBJECT

public:
    // Values that can be edited with the mouse
    enum ValueType
    {
        CUTOFF,
        RESONANCE
    };

    // Modulation of the cutoff by the modulation envelope and the modulation LFO
    struct Modulation
    {
        double envelopeToCutoff; // Cents
        double lfoToCutoff;      // Cents
        double envelopeDelay, envelopeAttack, envelopeHold, envelopeDecay, envelopeRelease; // Seconds
        double envelopeSustain;  // Level between 0 and 1
        double lfoDelay, lfoFrequency;
    };

    explicit GraphicsViewFilter(QWidget * parent = nullptr);

    // Filters to draw (cutoff in Hz, resonance in dB), the main one having a point for changing its cutoff and its resonance
    void clearFilters();
    void addFilter(double cutoff, double resonance, bool isMain);

    // Bounds and texts of the values edited
    void setValueRange(ValueType type, double min, double max);
    void setValueText(ValueType type, QString label, QString suffix, int decimals);

    // Stop a possible edition, without notification
    // Return true if values have been changed
    bool abortEdition();

    // Modulation of the main filter: the swept frequencies are displayed
    void setModulation(const Modulation &modulation);
    void clearModulation();

    // Time of the key release
    void setReleaseTime(double releaseTime);

    // Time pointed in the graphs above (negative: none), the main filter is then displayed at this time
    void setTime(double time);

    // Response in dB at a frequency, as computed by the synthesizer (biquad, half of the resonance compensated)
    static double getResponse(double frequency, double cutoff, double resonance);

signals:
    // Values being changed by dragging the point
    void valuesEdited(QList<int> valueTypes, QList<double> values);
    void editionFinished();
    void editionCancelled();

    // Values to restore (double click on the point)
    void resetRequested(QList<int> valueTypes);

protected:
    void paintEvent(QPaintEvent * event) override;
    void mousePressEvent(QMouseEvent * event) override;
    void mouseMoveEvent(QMouseEvent * event) override;
    void mouseReleaseEvent(QMouseEvent * event) override;
    void mouseDoubleClickEvent(QMouseEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;
    void leaveEvent(QEvent * event) override;

private:
    struct Filter
    {
        double cutoff;
        double resonance;
        bool isMain;
    };

    double getEnvelopeLevel(double time);
    double getCutoffAt(const Filter &filter, double time);
    void getSweptRange(const Filter &filter, double &minCutoff, double &maxCutoff);
    double frequencyToX(double frequency);
    double xToFrequency(double x);
    double levelToY(double level);
    int getMainFilter();
    QPointF getHandlePosition();
    bool isOnHandle(QPoint pos);
    void updateHover();
    void stopEdition(bool isCancelled);
    QString valueToString(ValueType type, double value);
    void drawResponse(QPainter * painter, double cutoff, double resonance, QPen pen);
    static QString frequencyToString(double frequency);

    QList<Filter> _filters;
    bool _withModulation;
    Modulation _modulation;
    double _releaseTime;
    double _time;
    QColor _backgroundColor, _textColor, _curveColor, _bandColor;

    // Point hovered or dragged
    QPoint _mousePos;
    bool _isHovered, _isEditing, _valuesEdited;
    bool _axisXActive, _axisYActive;
    QPoint _editStartPos, _editLastPos;
    double _editX, _editY; // Pixels, finer with shift
    double _editStartCutoff, _editStartResonance;

    // Bounds and texts of the values
    QMap<int, QPair<double, double> > _valueRanges;
    QMap<int, QString> _valueLabels;
    QMap<int, QString> _valueSuffixes;
    QMap<int, int> _valueDecimals;
};

#endif // GRAPHICSVIEWFILTER_H
