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


#ifndef PAGEENVELOPE_H
#define PAGEENVELOPE_H

#include "page.h"
#include "soundfontmanager.h"
#include "envelop.h"
class GraphicsViewEnvelop;
class GraphicsViewLfo;
class GraphicsViewFilter;
class QDoubleSpinBox;
class QPushButton;
class QToolButton;
class QScrollBar;
class QFrame;
class QTableWidget;
class QTableWidgetItem;

// Page with three sections sharing the width: the envelopes, the LFOs (same time axis) and the filter
class PageEnvelope : public Page
{
    Q_OBJECT

public:
    explicit PageEnvelope(QWidget *parent = nullptr);
    ~PageEnvelope();

    bool isSuitableFor(ElementType elementType) override { return elementType == elementInst || elementType == elementInstSmpl; }
    QString getLabel() override { return tr("Envelopes, LFOs, filter"); }
    QString getIconName() override { return ":/icons/adsr.svg"; }

protected:
    void updateInterface(QString editingSource) override;

private slots:
    void onEnvelopeTypeClicked();
    void onLfoTypeClicked();
    void onFieldEdited();
    void onFieldResetClicked();
    void onGraphValuesEdited(QList<int> valueTypes);
    void onGraphEditionFinished();
    void onGraphEditionCancelled();
    void onGraphResetRequested(QList<int> valueTypes);
    void onLfoValuesEdited(QList<int> valueTypes, QList<double> values);
    void onLfoResetRequested(QList<int> valueTypes);
    void onFilterValuesEdited(QList<int> valueTypes, QList<double> values);
    void onFilterResetRequested(QList<int> valueTypes);
    void onEnvelopeTimeHovered(double time);
    void onLfoTimeHovered(double time);
    void onDisplayedRangeChanged(double offset, double range, double tickStep, double releaseTime);

private:
    // Fields on the right of the graphs, the attribute edited depending on the envelope and LFO displayed
    enum FieldRole
    {
        ENVELOPE_DELAY,
        ENVELOPE_ATTACK,
        ENVELOPE_HOLD,
        ENVELOPE_DECAY,
        ENVELOPE_SUSTAIN,
        ENVELOPE_RELEASE,
        ENVELOPE_KEY_TO_HOLD,
        ENVELOPE_KEY_TO_DECAY,
        ENVELOPE_TO_PITCH,
        ENVELOPE_TO_FILTER,
        LFO_DELAY,
        LFO_FREQUENCY,
        LFO_TO_PITCH,
        LFO_TO_FILTER,
        LFO_TO_VOLUME,
        FILTER_CUTOFF,
        FILTER_RESONANCE
    };

    // Row of a table on the right of the graphs
    struct Field
    {
        FieldRole role;
        QTableWidget * table;
        int row;
        QTableWidgetItem * label;
        QDoubleSpinBox * spinBox;
        QToolButton * resetButton;
    };

    QFrame * createPanel(QString title, QList<QPushButton *> typeButtons, QList<FieldRole> roles);
    void createField(QTableWidget * table, int row, FieldRole role);
    QString getFieldName(FieldRole role);
    QPushButton * createTypeButton(QString text, QColor color);
    QFrame * createSeparator();
    void alignPanels(QList<QFrame *> panels);
    void configureFields();
    void populate();
    void fillEditor();
    void enableEditor(bool isEnabled);
    void stopSignals(bool isStopped);
    AttributeType getAttribute(FieldRole role);
    AttributeType getAttribute(Envelop::ValueType valueType);
    QString getSuffix(AttributeType champ);
    void addEnvelop(EltID id, bool isVolume, bool isMain);
    void addSample(EltID idInstSmpl);
    void addLfos(EltID id, bool isMain);
    void addFilter(EltID id, bool isMain);
    void getKeyRange(EltID id, int &keyMin, int &keyMax);
    QString getName(EltID id);
    double computeValue(EltID id, AttributeType champ, bool &isOverridden);
    double computeValue(EltID id, AttributeType champ);
    void processEdit(AttributeType champ, double value);
    void processClear(AttributeType champ);
    void processGraphEdit(QList<AttributeType> champs, QList<double> values);
    void processGraphReset(QList<AttributeType> champs);
    void getRealLimits(AttributeType champ, double &min, double &max);
    AttributeType getLfoAttribute(int valueType);
    AttributeType getFilterAttribute(int valueType);

    GraphicsViewEnvelop * _graphEnvelope;
    GraphicsViewLfo * _graphLfo;
    GraphicsViewFilter * _graphFilter;
    QScrollBar * _scrollBar;
    QPushButton * _pushVolume;
    QPushButton * _pushModulation;
    QPushButton * _pushModLfo;
    QPushButton * _pushVibLfo;
    QList<Field> _fields;
    bool _isVolume;
    bool _isModLfo;
    QColor _modLfoColor, _vibLfoColor;
    QMap<int, EltID> _mainEnvelops; // Envelops that can be edited in the graph
};

#endif // PAGEENVELOPE_H
