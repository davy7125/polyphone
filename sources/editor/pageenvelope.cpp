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


#include "pageenvelope.h"
#include "contextmanager.h"
#include "graphicsviewenvelop.h"
#include "graphicsviewlfo.h"
#include "graphicsviewfilter.h"
#include <QLabel>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QToolButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QPainter>
#include <QScrollBar>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <qmath.h>

PageEnvelope::PageEnvelope(QWidget *parent) :
    Page(parent, "page:env"),
    _isVolume(true),
    _isModLfo(true)
{
    // Colors of the LFOs, on the dark background of the graphs
    _modLfoColor = QColor(200, 140, 240);
    _vibLfoColor = QColor(77, 208, 196);

    // Graphs, the LFOs sharing the time axis of the envelopes
    _graphEnvelope = new GraphicsViewEnvelop(this);
    _graphEnvelope->setMinimumSize(200, 100);
    _graphLfo = new GraphicsViewLfo(this);
    _graphLfo->setMinimumHeight(50);
    _graphLfo->setEnvelopeView(_graphEnvelope);
    _graphFilter = new GraphicsViewFilter(this);
    _graphFilter->setMinimumHeight(60);
    _scrollBar = new QScrollBar(Qt::Horizontal, this);
    _scrollBar->setMaximum(0);
    _scrollBar->setSingleStep(200);
    _graphEnvelope->linkSliderX(_scrollBar);
    connect(_scrollBar, SIGNAL(valueChanged(int)), _graphEnvelope, SLOT(setPosX(int)));
    connect(_graphEnvelope, SIGNAL(valuesEdited(QList<int>)), this, SLOT(onGraphValuesEdited(QList<int>)));
    connect(_graphEnvelope, SIGNAL(editionFinished()), this, SLOT(onGraphEditionFinished()));
    connect(_graphEnvelope, SIGNAL(editionCancelled()), this, SLOT(onGraphEditionCancelled()));
    connect(_graphEnvelope, SIGNAL(resetRequested(QList<int>)), this, SLOT(onGraphResetRequested(QList<int>)));
    connect(_graphEnvelope, SIGNAL(displayedRangeChanged(double,double,double,double)),
            this, SLOT(onDisplayedRangeChanged(double,double,double,double)));
    connect(_graphEnvelope, SIGNAL(timeHovered(double)), this, SLOT(onEnvelopeTimeHovered(double)));
    connect(_graphLfo, SIGNAL(timeHovered(double)), this, SLOT(onLfoTimeHovered(double)));
    connect(_graphLfo, SIGNAL(valuesEdited(QList<int>,QList<double>)), this, SLOT(onLfoValuesEdited(QList<int>,QList<double>)));
    connect(_graphLfo, SIGNAL(editionFinished()), this, SLOT(onGraphEditionFinished()));
    connect(_graphLfo, SIGNAL(editionCancelled()), this, SLOT(onGraphEditionCancelled()));
    connect(_graphLfo, SIGNAL(resetRequested(QList<int>)), this, SLOT(onLfoResetRequested(QList<int>)));
    connect(_graphFilter, SIGNAL(valuesEdited(QList<int>,QList<double>)), this, SLOT(onFilterValuesEdited(QList<int>,QList<double>)));
    connect(_graphFilter, SIGNAL(editionFinished()), this, SLOT(onGraphEditionFinished()));
    connect(_graphFilter, SIGNAL(editionCancelled()), this, SLOT(onGraphEditionCancelled()));
    connect(_graphFilter, SIGNAL(resetRequested(QList<int>)), this, SLOT(onFilterResetRequested(QList<int>)));

    // Envelope panel
    _pushVolume = createTypeButton(tr("Volume"), ContextManager::theme()->getFixedColor(ThemeManager::GREEN, ThemeManager::LIST_BACKGROUND));
    _pushModulation = createTypeButton(tr("Modulation"), ContextManager::theme()->getFixedColor(ThemeManager::RED, ThemeManager::LIST_BACKGROUND));
    _pushVolume->setChecked(true);
    connect(_pushVolume, SIGNAL(clicked()), this, SLOT(onEnvelopeTypeClicked()));
    connect(_pushModulation, SIGNAL(clicked()), this, SLOT(onEnvelopeTypeClicked()));
    QFrame * envelopePanel = createPanel(tr("Envelope"), QList<QPushButton *>() << _pushVolume << _pushModulation,
                                         QList<FieldRole>() << ENVELOPE_DELAY << ENVELOPE_ATTACK << ENVELOPE_HOLD << ENVELOPE_DECAY
                                                            << ENVELOPE_SUSTAIN << ENVELOPE_RELEASE << ENVELOPE_KEY_TO_HOLD
                                                            << ENVELOPE_KEY_TO_DECAY << ENVELOPE_TO_PITCH << ENVELOPE_TO_FILTER);

    // LFO panel
    _pushModLfo = createTypeButton(tr("Modulation"), _modLfoColor);
    _pushVibLfo = createTypeButton(tr("Vibrato"), _vibLfoColor);
    _pushModLfo->setChecked(true);
    connect(_pushModLfo, SIGNAL(clicked()), this, SLOT(onLfoTypeClicked()));
    connect(_pushVibLfo, SIGNAL(clicked()), this, SLOT(onLfoTypeClicked()));
    QFrame * lfoPanel = createPanel(tr("LFO"), QList<QPushButton *>() << _pushModLfo << _pushVibLfo,
                                    QList<FieldRole>() << LFO_DELAY << LFO_FREQUENCY << LFO_TO_PITCH << LFO_TO_FILTER << LFO_TO_VOLUME);

    // Filter panel, with only one curve
    QFrame * filterPanel = createPanel(tr("Filter"), QList<QPushButton *>(), QList<FieldRole>() << FILTER_CUTOFF << FILTER_RESONANCE);

    // Same width for the panels and their columns
    // (computed with the units and ranges of the modulation envelope, which has the most fields)
    _isVolume = false;
    configureFields();
    _isVolume = true;
    alignPanels(QList<QFrame *>() << envelopePanel << lfoPanel << filterPanel);

    // Sections
    QWidget * envelopeSection = new QWidget(this);
    QHBoxLayout * envelopeLayout = new QHBoxLayout(envelopeSection);
    envelopeLayout->setContentsMargins(0, 0, 0, 0);
    envelopeLayout->setSpacing(0);
    envelopeLayout->addWidget(_graphEnvelope, 1);
    envelopeLayout->addWidget(envelopePanel);

    QWidget * lfoSection = new QWidget(this);
    QGridLayout * lfoLayout = new QGridLayout(lfoSection);
    lfoLayout->setContentsMargins(0, 0, 0, 0);
    lfoLayout->setSpacing(0);
    lfoLayout->addWidget(_graphLfo, 0, 0);
    lfoLayout->addWidget(_scrollBar, 1, 0);
    lfoLayout->addWidget(lfoPanel, 0, 1, 2, 1);
    lfoLayout->setColumnStretch(0, 1);

    QWidget * filterSection = new QWidget(this);
    QHBoxLayout * filterLayout = new QHBoxLayout(filterSection);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(0);
    filterLayout->addWidget(_graphFilter, 1);
    filterLayout->addWidget(filterPanel);

    // Each section takes a third of the height: their size hints are ignored and they share the same minimum height
    QList<QWidget *> sections;
    sections << envelopeSection << lfoSection << filterSection;
    int minimumHeight = 0;
    foreach (QWidget * section, sections)
        minimumHeight = qMax(minimumHeight, section->minimumSizeHint().height());
    QVBoxLayout * mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    for (int i = 0; i < sections.count(); i++)
    {
        if (i > 0)
            mainLayout->addWidget(createSeparator());
        sections[i]->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Ignored);
        sections[i]->setMinimumHeight(minimumHeight);
        mainLayout->addWidget(sections[i], 1);
    }

    // Bounds of the values edited in the graph (sustain excepted, stored as a level)
    QList<Envelop::ValueType> valueTypes;
    valueTypes << Envelop::DELAY << Envelop::ATTACK << Envelop::HOLD << Envelop::DECAY << Envelop::RELEASE
               << Envelop::KEYNUM_TO_HOLD << Envelop::KEYNUM_TO_DECAY;
    double min, max;
    foreach (Envelop::ValueType valueType, valueTypes)
    {
        getRealLimits(getAttribute(valueType), min, max);
        _graphEnvelope->setValueRange(valueType, min, max);
    }
    getRealLimits(champ_delayModLFO, min, max); // Same limits for the vibrato LFO
    _graphLfo->setValueRange(GraphicsViewLfo::DELAY, min, max);
    getRealLimits(champ_freqModLFO, min, max);
    _graphLfo->setValueRange(GraphicsViewLfo::FREQUENCY, min, max);
    getRealLimits(champ_initialFilterFc, min, max);
    _graphFilter->setValueRange(GraphicsViewFilter::CUTOFF, min, max);
    getRealLimits(champ_initialFilterQ, min, max);
    _graphFilter->setValueRange(GraphicsViewFilter::RESONANCE, min, max);

    configureFields();
}

PageEnvelope::~PageEnvelope() {}

QPushButton * PageEnvelope::createTypeButton(QString text, QColor color)
{
    // Legend: square of the color of the curve, followed by a space before the text
    QPixmap pixmap(15, 10);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.fillRect(0, 0, 10, 10, color);
    painter.end();

    QPushButton * button = new QPushButton(text, this);
    button->setIcon(pixmap);
    button->setIconSize(pixmap.size());
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

QString PageEnvelope::getFieldName(FieldRole role)
{
    switch (role)
    {
    case ENVELOPE_DELAY: case LFO_DELAY: return tr("Delay");
    case ENVELOPE_ATTACK: return tr("Attack");
    case ENVELOPE_HOLD: return tr("Hold");
    case ENVELOPE_DECAY: return tr("Decay");
    case ENVELOPE_SUSTAIN: return tr("Sustain");
    case ENVELOPE_RELEASE: return tr("Release");
    case ENVELOPE_KEY_TO_HOLD: return tr("Key → Hold");
    case ENVELOPE_KEY_TO_DECAY: return tr("Key → Decay");
    case ENVELOPE_TO_PITCH: case LFO_TO_PITCH: return tr("→ Pitch");
    case ENVELOPE_TO_FILTER: case LFO_TO_FILTER: return tr("→ Filter");
    case LFO_FREQUENCY: return tr("Frequency");
    case LFO_TO_VOLUME: return tr("→ Volume");
    case FILTER_CUTOFF: return tr("Cutoff");
    case FILTER_RESONANCE: return tr("Resonance");
    }
    return "";
}

void PageEnvelope::createField(QTableWidget * table, int row, FieldRole role)
{
    Field field;
    field.role = role;
    field.table = table;
    field.row = row;

    // Name of the parameter
    field.label = new QTableWidgetItem(getFieldName(role));
    field.label->setFlags(Qt::ItemIsEnabled);
    table->setItem(row, 0, field.label);

    // Value, filling its cell
    field.spinBox = new QDoubleSpinBox();
    field.spinBox->setFrame(false);
    field.spinBox->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    field.spinBox->setKeyboardTracking(false);
    table->setCellWidget(row, 1, field.spinBox);

    // Button for removing the value of the division (grayed if there is no value)
    QIcon icon(ContextManager::theme()->getColoredSvg(":/icons/edit-undo.svg", QSize(16, 16), ThemeManager::LIST_TEXT));
    QMap<QString, QString> replacement;
    replacement["currentColor"] = ContextManager::theme()->getColor(ThemeManager::LIST_TEXT, ThemeManager::DISABLED).name();
    icon.addPixmap(ContextManager::theme()->getColoredSvg(":/icons/edit-undo.svg", QSize(16, 16), replacement), QIcon::Disabled);
    field.resetButton = new QToolButton();
    field.resetButton->setAutoRaise(true);
    field.resetButton->setIcon(icon);
    field.resetButton->setToolTip(tr("Restore the default value"));
    field.resetButton->setCursor(Qt::PointingHandCursor);
    table->setCellWidget(row, 2, field.resetButton);

    connect(field.spinBox, SIGNAL(editingFinished()), this, SLOT(onFieldEdited()));
    connect(field.resetButton, SIGNAL(clicked()), this, SLOT(onFieldResetClicked()));
    _fields << field;
}

QFrame * PageEnvelope::createPanel(QString title, QList<QPushButton *> typeButtons, QList<FieldRole> roles)
{
    QString border = ContextManager::theme()->getColor(ThemeManager::BORDER).name();
    QFrame * panel = new QFrame(this);
    panel->setObjectName("panel");
    panel->setStyleSheet("QFrame#panel{border:0;border-left:1px solid " + border + "}");
    QVBoxLayout * layout = new QVBoxLayout(panel);
    layout->setContentsMargins(1, 0, 0, 0);
    layout->setSpacing(0);

    // Header: title, then the choice of the curve edited (segmented control, as in the corner of the table)
    QColor windowBackground = ContextManager::theme()->getColor(ThemeManager::WINDOW_BACKGROUND);
    QColor windowText = ContextManager::theme()->getColor(ThemeManager::WINDOW_TEXT);
    QString highlighted = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND).name();
    QWidget * header = new QWidget(panel);
    header->setObjectName("header");
    header->setAttribute(Qt::WA_StyledBackground, true);
    header->setStyleSheet(
        "QWidget#header{background:" + windowBackground.name() + ";border-bottom:1px solid " + border + "}"
        "QLabel{color:" + windowText.name() + ";font-weight:bold}"
        "QPushButton{background:transparent;color:" + windowText.name() + ";border:1px solid " + border + ";padding:2px 6px}"
        "QPushButton:hover{background:" + ThemeManager::mix(windowBackground, windowText, 0.12).name() + "}"
        "QPushButton:checked{background:" + highlighted + ";color:" +
        ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT).name() + "}"
        "QPushButton[segment=\"first\"]{border-top-left-radius:3px;border-bottom-left-radius:3px}"
        "QPushButton[segment=\"last\"]{border-left:0;border-top-right-radius:3px;border-bottom-right-radius:3px}"
        "QPushButton[segment=\"middle\"]{border-left:0}");
    QVBoxLayout * headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(6, 4, 6, 6);
    headerLayout->setSpacing(4);
    headerLayout->addWidget(new QLabel(title, header));
    if (!typeButtons.isEmpty())
    {
        QHBoxLayout * buttonLayout = new QHBoxLayout();
        buttonLayout->setSpacing(0);
        for (int i = 0; i < typeButtons.count(); i++)
        {
            typeButtons[i]->setParent(header);
            typeButtons[i]->setProperty("segment", i == 0 ? "first" : (i == typeButtons.count() - 1 ? "last" : "middle"));
            buttonLayout->addWidget(typeButtons[i], 1);
        }
        headerLayout->addLayout(buttonLayout);
    }
    layout->addWidget(header);

    // Parameters: name, value and button for removing the value, with a vertical scroll bar if the height is not enough
    QTableWidget * table = new QTableWidget(static_cast<int>(roles.count()), 3, panel);
    table->setStyleSheet(ContextManager::theme()->getTableTheme() + "QTableWidget{border:0}");
    table->horizontalHeader()->hide();
    table->verticalHeader()->hide();
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFocusPolicy(Qt::NoFocus);
    table->setWordWrap(false);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    for (int row = 0; row < roles.count(); row++)
        createField(table, row, roles[row]);

    // Sizes of the rows and of the last column, the others being set by alignPanels()
    // (the last column stretches: it includes the room for the vertical scroll bar if it is hidden)
    const Field &field = _fields.last();
    int rowHeight = qMax(field.spinBox->sizeHint().height(), field.resetButton->sizeHint().height()) + 1;
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->verticalHeader()->setDefaultSectionSize(rowHeight);
    table->horizontalHeader()->setMinimumSectionSize(0);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->setColumnWidth(2, qMax(rowHeight, field.resetButton->sizeHint().width() + 1));
    table->setMinimumHeight(2 * rowHeight);
    layout->addWidget(table, 1);

    return panel;
}

void PageEnvelope::alignPanels(QList<QFrame *> panels)
{
    // Columns shared by all tables: widest name (possibly in bold), widest value, button for removing the value
    QTableWidget * firstTable = _fields.first().table;
    QFont fontB = firstTable->font();
    fontB.setBold(true);
    int nameWidth = 0;
    int valueWidth = 0;
    foreach (Field field, _fields)
    {
        nameWidth = qMax(nameWidth, QFontMetrics(fontB).horizontalAdvance(field.label->text()));
        valueWidth = qMax(valueWidth, field.spinBox->sizeHint().width());
    }
    nameWidth += 12;
    int resetWidth = firstTable->columnWidth(2);
    int scrollBarWidth = firstTable->verticalScrollBar()->sizeHint().width();

    // Same width for the panels, so that the graphs on the left share the time axis,
    // with room for the vertical scroll bar so that it never hides the values
    int leftMargin = panels.first()->layout()->contentsMargins().left();
    int panelWidth = nameWidth + valueWidth + resetWidth + scrollBarWidth;
    foreach (QFrame * panel, panels)
        panelWidth = qMax(panelWidth, panel->findChild<QWidget *>("header")->sizeHint().width());
    panelWidth += leftMargin;

    // The value column takes the extra width; the room for the scroll bar is on the right of the reset buttons,
    // in the last column: the columns are aligned whether a table scrolls or not
    foreach (QFrame * panel, panels)
    {
        panel->setFixedWidth(panelWidth);
        QTableWidget * table = panel->findChild<QTableWidget *>();
        table->setColumnWidth(0, nameWidth);
        table->setColumnWidth(1, panelWidth - leftMargin - nameWidth - resetWidth - scrollBarWidth);
    }
    foreach (Field field, _fields)
        field.resetButton->setFixedWidth(resetWidth - 1); // Without the grid line, on the left of the cell
}

QFrame * PageEnvelope::createSeparator()
{
    QFrame * separator = new QFrame(this);
    separator->setFixedHeight(1);
    separator->setStyleSheet("QFrame{border:0;background:" + ContextManager::theme()->getColor(ThemeManager::BORDER).name() + "}");
    return separator;
}

void PageEnvelope::updateInterface(QString editingSource)
{
    Q_UNUSED(editingSource)
    enableEditor(_currentIds.count() == 1);
    populate();
}

void PageEnvelope::onEnvelopeTypeClicked()
{
    bool isVolume = (sender() == _pushVolume);
    if (isVolume != _isVolume)
    {
        _isVolume = isVolume;
        populate();
    }
}

void PageEnvelope::onLfoTypeClicked()
{
    bool isModLfo = (sender() == _pushModLfo);
    if (isModLfo != _isModLfo)
    {
        _isModLfo = isModLfo;
        populate();
    }
}

AttributeType PageEnvelope::getAttribute(FieldRole role)
{
    switch (role)
    {
    case ENVELOPE_DELAY: return _isVolume ? champ_delayVolEnv : champ_delayModEnv;
    case ENVELOPE_ATTACK: return _isVolume ? champ_attackVolEnv : champ_attackModEnv;
    case ENVELOPE_HOLD: return _isVolume ? champ_holdVolEnv : champ_holdModEnv;
    case ENVELOPE_DECAY: return _isVolume ? champ_decayVolEnv : champ_decayModEnv;
    case ENVELOPE_SUSTAIN: return _isVolume ? champ_sustainVolEnv : champ_sustainModEnv;
    case ENVELOPE_RELEASE: return _isVolume ? champ_releaseVolEnv : champ_releaseModEnv;
    case ENVELOPE_KEY_TO_HOLD: return _isVolume ? champ_keynumToVolEnvHold : champ_keynumToModEnvHold;
    case ENVELOPE_KEY_TO_DECAY: return _isVolume ? champ_keynumToVolEnvDecay : champ_keynumToModEnvDecay;
    case ENVELOPE_TO_PITCH: return _isVolume ? champ_unknown : champ_modEnvToPitch;
    case ENVELOPE_TO_FILTER: return _isVolume ? champ_unknown : champ_modEnvToFilterFc;
    case LFO_DELAY: return _isModLfo ? champ_delayModLFO : champ_delayVibLFO;
    case LFO_FREQUENCY: return _isModLfo ? champ_freqModLFO : champ_freqVibLFO;
    case LFO_TO_PITCH: return _isModLfo ? champ_modLfoToPitch : champ_vibLfoToPitch;
    case LFO_TO_FILTER: return _isModLfo ? champ_modLfoToFilterFc : champ_unknown;
    case LFO_TO_VOLUME: return _isModLfo ? champ_modLfoToVolume : champ_unknown;
    case FILTER_CUTOFF: return champ_initialFilterFc;
    case FILTER_RESONANCE: return champ_initialFilterQ;
    }
    return champ_unknown;
}

AttributeType PageEnvelope::getAttribute(Envelop::ValueType valueType)
{
    switch (valueType)
    {
    case Envelop::DELAY: return getAttribute(ENVELOPE_DELAY);
    case Envelop::ATTACK: return getAttribute(ENVELOPE_ATTACK);
    case Envelop::HOLD: return getAttribute(ENVELOPE_HOLD);
    case Envelop::DECAY: return getAttribute(ENVELOPE_DECAY);
    case Envelop::SUSTAIN: return getAttribute(ENVELOPE_SUSTAIN);
    case Envelop::RELEASE: return getAttribute(ENVELOPE_RELEASE);
    case Envelop::KEYNUM_TO_HOLD: return getAttribute(ENVELOPE_KEY_TO_HOLD);
    case Envelop::KEYNUM_TO_DECAY: return getAttribute(ENVELOPE_KEY_TO_DECAY);
    default: break;
    }
    return champ_unknown;
}

QString PageEnvelope::getSuffix(AttributeType champ)
{
    switch (champ)
    {
    case champ_delayVolEnv: case champ_attackVolEnv: case champ_holdVolEnv: case champ_decayVolEnv: case champ_releaseVolEnv:
    case champ_delayModEnv: case champ_attackModEnv: case champ_holdModEnv: case champ_decayModEnv: case champ_releaseModEnv:
    case champ_delayModLFO: case champ_delayVibLFO:
        return tr(" s", "unit for second");
    case champ_sustainVolEnv: case champ_modLfoToVolume: case champ_initialFilterQ:
        return tr(" dB", "unit for decibels");
    case champ_sustainModEnv:
        return tr("%", "percentage");
    case champ_freqModLFO: case champ_freqVibLFO: case champ_initialFilterFc:
        return tr(" Hz", "unit for hertz");
    case champ_modEnvToPitch: case champ_modEnvToFilterFc: case champ_modLfoToPitch: case champ_modLfoToFilterFc:
    case champ_vibLfoToPitch:
        return tr(" c", "unit for cents");
    default:
        break;
    }
    return "";
}

void PageEnvelope::configureFields()
{
    // Attributes edited, depending on the envelope and the LFO displayed
    foreach (Field field, _fields)
    {
        AttributeType champ = getAttribute(field.role);
        bool isVisible = (champ != champ_unknown);
        field.table->setRowHidden(field.row, !isVisible);
        if (!isVisible)
            continue;

        int min, max;
        Attribute::getLimit(champ, false, min, max);
        AttributeValue minValue, maxValue;
        minValue.shValue = static_cast<qint16>(min);
        maxValue.shValue = static_cast<qint16>(max);
        int decimals = Attribute::getDecimals(champ, false);
        field.spinBox->setDecimals(decimals);
        field.spinBox->setRange(Attribute::toRealValue(champ, false, minValue), Attribute::toRealValue(champ, false, maxValue));
        field.spinBox->setSuffix(getSuffix(champ));
        field.spinBox->setSingleStep(champ == champ_initialFilterFc ? 100 : (decimals == 3 ? 0.1 : 1));
    }

    // Texts of the values in the graph
    foreach (Field field, _fields)
    {
        Envelop::ValueType valueType;
        switch (field.role)
        {
        case ENVELOPE_DELAY: valueType = Envelop::DELAY; break;
        case ENVELOPE_ATTACK: valueType = Envelop::ATTACK; break;
        case ENVELOPE_HOLD: valueType = Envelop::HOLD; break;
        case ENVELOPE_DECAY: valueType = Envelop::DECAY; break;
        case ENVELOPE_SUSTAIN: valueType = Envelop::SUSTAIN; break;
        case ENVELOPE_RELEASE: valueType = Envelop::RELEASE; break;
        case ENVELOPE_KEY_TO_HOLD: valueType = Envelop::KEYNUM_TO_HOLD; break;
        case ENVELOPE_KEY_TO_DECAY: valueType = Envelop::KEYNUM_TO_DECAY; break;
        case LFO_DELAY:
            _graphLfo->setValueText(GraphicsViewLfo::DELAY, field.label->text(), field.spinBox->suffix(), field.spinBox->decimals());
            continue;
        case LFO_FREQUENCY:
            _graphLfo->setValueText(GraphicsViewLfo::FREQUENCY, field.label->text(), field.spinBox->suffix(), field.spinBox->decimals());
            continue;
        case FILTER_CUTOFF:
            _graphFilter->setValueText(GraphicsViewFilter::CUTOFF, field.label->text(), field.spinBox->suffix(), field.spinBox->decimals());
            continue;
        case FILTER_RESONANCE:
            _graphFilter->setValueText(GraphicsViewFilter::RESONANCE, field.label->text(), field.spinBox->suffix(), field.spinBox->decimals());
            continue;
        default: continue;
        }
        _graphEnvelope->setValueText(valueType, field.label->text(), field.spinBox->suffix(), field.spinBox->decimals());
    }
}

void PageEnvelope::populate()
{
    // Keep the changes of a possible edition in a graph
    bool withChanges = _graphEnvelope->abortEdition();
    withChanges = _graphLfo->abortEdition() || withChanges;
    withChanges = _graphFilter->abortEdition() || withChanges;
    if (withChanges)
        _sf2->endEditing(_editingSource);

    stopSignals(true);

    // Initialize the editor values
    configureFields();
    fillEditor();

    // Envelopes
    _mainEnvelops.clear();
    _graphEnvelope->clearEnvelops();
    for (int i = 0; i < _currentIds.count(); i++)
    {
        // The other envelop in secondary (thin line), then the envelop edited
        EltID id = _currentIds[i];
        addEnvelop(id, !_isVolume, false);
        addEnvelop(id, _isVolume, true);
    }
    _graphEnvelope->computeEnvelops();

    // Sample
    if (_currentIds.count() == 1 && _currentIds[0].typeElement == elementInstSmpl)
        addSample(_currentIds[0]);
    else
        _graphEnvelope->clearSample();

    // LFOs and filter
    _graphLfo->clearLfos();
    _graphFilter->clearFilters();
    _graphFilter->clearModulation();
    for (int i = 0; i < _currentIds.count(); i++)
    {
        addLfos(_currentIds[i], _currentIds.count() == 1);
        addFilter(_currentIds[i], _currentIds.count() == 1);
    }
    _graphFilter->setReleaseTime(_graphEnvelope->getReleaseTime());

    _graphEnvelope->repaint();
    _graphLfo->update();
    _graphFilter->update();

    stopSignals(false);
}

void PageEnvelope::fillEditor()
{
    if (_currentIds.count() == 1)
    {
        EltID id = _currentIds[0];
        foreach (Field field, _fields)
        {
            AttributeType champ = getAttribute(field.role);
            if (champ == champ_unknown)
                continue;
            bool isOverridden;
            field.spinBox->setValue(computeValue(id, champ, isOverridden));
            QFont font = field.table->font();
            font.setBold(isOverridden);
            field.label->setFont(font);
            field.resetButton->setEnabled(isOverridden);
        }
    }
}

double PageEnvelope::computeValue(EltID id, AttributeType champ, bool &isOverridden)
{
    if (_sf2->isSet(id, champ))
    {
        isOverridden = true;
        return Attribute::toRealValue(champ, false, _sf2->get(id, champ));
    }

    // Default value
    double value = Attribute::getDefaultRealValue(champ, false);
    if (id.typeElement == elementInstSmpl)
    {
        // Global value?
        EltID id2 = id;
        id2.typeElement = elementInst;
        if (_sf2->isSet(id2, champ))
            value = Attribute::toRealValue(champ, false, _sf2->get(id2, champ));
    }
    isOverridden = false;
    return value;
}

double PageEnvelope::computeValue(EltID id, AttributeType champ)
{
    bool isOverridden;
    return computeValue(id, champ, isOverridden);
}

void PageEnvelope::getKeyRange(EltID id, int &keyMin, int &keyMax)
{
    keyMin = 0;
    keyMax = 127;
    if (_sf2->isSet(id, champ_keyRange))
    {
        AttributeValue val = _sf2->get(id, champ_keyRange);
        keyMin = val.rValue.byLo;
        keyMax = val.rValue.byHi;
    }
    else if (id.typeElement == elementInstSmpl)
    {
        // Global value?
        EltID id2 = id;
        id2.typeElement = elementInst;
        if (_sf2->isSet(id2, champ_keyRange))
        {
            AttributeValue val = _sf2->get(id2, champ_keyRange);
            keyMin = val.rValue.byLo;
            keyMax = val.rValue.byHi;
        }
    }
}

void PageEnvelope::addEnvelop(EltID id, bool isVolume, bool isMain)
{
    int index = _graphEnvelope->addEnvelop();
    _graphEnvelope->setEnvelopStyle(index, id.typeElement == elementInst, isVolume, isMain);
    _graphEnvelope->setEnvelopName(index, getName(id));
    if (isMain)
        _mainEnvelops[index] = id;

    bool isOverridden = false;
    if (isVolume)
    {
        _graphEnvelope->setValue(index, Envelop::DELAY, computeValue(id, champ_delayVolEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::ATTACK, computeValue(id, champ_attackVolEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::HOLD, computeValue(id, champ_holdVolEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::DECAY, computeValue(id, champ_decayVolEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::SUSTAIN, 1. - computeValue(id, champ_sustainVolEnv, isOverridden) / 144., isOverridden);
        _graphEnvelope->setValue(index, Envelop::RELEASE, computeValue(id, champ_releaseVolEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::KEYNUM_TO_HOLD, computeValue(id, champ_keynumToVolEnvHold, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::KEYNUM_TO_DECAY, computeValue(id, champ_keynumToVolEnvDecay, isOverridden), isOverridden);
    }
    else
    {
        _graphEnvelope->setValue(index, Envelop::DELAY, computeValue(id, champ_delayModEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::ATTACK, computeValue(id, champ_attackModEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::HOLD, computeValue(id, champ_holdModEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::DECAY, computeValue(id, champ_decayModEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::SUSTAIN, 1. - computeValue(id, champ_sustainModEnv, isOverridden) / 100., isOverridden);
        _graphEnvelope->setValue(index, Envelop::RELEASE, computeValue(id, champ_releaseModEnv, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::KEYNUM_TO_HOLD, computeValue(id, champ_keynumToModEnvHold, isOverridden), isOverridden);
        _graphEnvelope->setValue(index, Envelop::KEYNUM_TO_DECAY, computeValue(id, champ_keynumToModEnvDecay, isOverridden), isOverridden);
    }

    // Keyrange of the envelop
    int keyMin, keyMax;
    getKeyRange(id, keyMin, keyMax);
    _graphEnvelope->setKeyRange(index, keyMin, keyMax);
}

void PageEnvelope::addLfos(EltID id, bool isMain)
{
    // LFO edited, and the other one in the background if only one element is displayed
    QList<bool> lfoTypes;
    lfoTypes << !_isModLfo << _isModLfo;
    foreach (bool isModLfo, lfoTypes)
    {
        bool isEdited = (isModLfo == _isModLfo);
        if (!isEdited && !isMain)
            continue;
        double delay = computeValue(id, isModLfo ? champ_delayModLFO : champ_delayVibLFO);
        double frequency = computeValue(id, isModLfo ? champ_freqModLFO : champ_freqVibLFO);
        _graphLfo->addLfo(delay, frequency, isModLfo ? _modLfoColor : _vibLfoColor, isEdited, isEdited && isMain);
    }
}

void PageEnvelope::addFilter(EltID id, bool isMain)
{
    _graphFilter->addFilter(computeValue(id, champ_initialFilterFc), computeValue(id, champ_initialFilterQ), isMain);
    if (!isMain)
        return;

    // Modulation of the cutoff, hold and decay being those of the key in the middle of the range (as in the envelope graph)
    int keyMin, keyMax;
    getKeyRange(id, keyMin, keyMax);
    double key = 0.5 * (keyMin + keyMax);
    GraphicsViewFilter::Modulation modulation;
    modulation.envelopeToCutoff = computeValue(id, champ_modEnvToFilterFc);
    modulation.lfoToCutoff = computeValue(id, champ_modLfoToFilterFc);
    modulation.envelopeDelay = computeValue(id, champ_delayModEnv);
    modulation.envelopeAttack = computeValue(id, champ_attackModEnv);
    modulation.envelopeHold = Envelop::getValueForKey(computeValue(id, champ_holdModEnv),
                                                      computeValue(id, champ_keynumToModEnvHold), key);
    modulation.envelopeDecay = Envelop::getValueForKey(computeValue(id, champ_decayModEnv),
                                                       computeValue(id, champ_keynumToModEnvDecay), key);
    modulation.envelopeSustain = 1. - computeValue(id, champ_sustainModEnv) / 100.;
    modulation.envelopeRelease = computeValue(id, champ_releaseModEnv);
    modulation.lfoDelay = computeValue(id, champ_delayModLFO);
    modulation.lfoFrequency = computeValue(id, champ_freqModLFO);
    _graphFilter->setModulation(modulation);
}

QString PageEnvelope::getName(EltID id)
{
    if (id.typeElement == elementInstSmpl)
    {
        // Name of the sample
        EltID idSmpl = id;
        idSmpl.typeElement = elementSmpl;
        idSmpl.indexElt = _sf2->get(id, champ_sampleID).dwValue;
        return _sf2->getQstr(idSmpl, champ_name);
    }
    return _sf2->getQstr(id, champ_name);
}

void PageEnvelope::addSample(EltID idInstSmpl)
{
    // Index of the sample
    EltID idSmpl = idInstSmpl;
    idSmpl.typeElement = elementSmpl;
    idSmpl.indexElt = _sf2->get(idInstSmpl, champ_sampleID).dwValue;

    // Data
    QVector<float> vData = _sf2->getDataFloat(idSmpl);

    // Parameters
    int sampleRate = _sf2->get(idSmpl, champ_dwSampleRate).dwValue;
    int startLoop = _sf2->get(idSmpl, champ_dwStartLoop).dwValue;
    int endLoop = _sf2->get(idSmpl, champ_dwEndLoop).dwValue;
    int loopMode = 0;
    if (_sf2->isSet(idInstSmpl, champ_sampleModes))
        loopMode = _sf2->get(idInstSmpl, champ_sampleModes).wValue;
    else
    {
        EltID idInst = idInstSmpl;
        idInst.typeElement = elementInst;
        if (_sf2->isSet(idInst, champ_sampleModes))
            loopMode = _sf2->get(idInst, champ_sampleModes).wValue;
    }

    // Adjust values
    if (startLoop < 0 || endLoop > vData.size())
        loopMode = 0;

    _graphEnvelope->setSample(vData, sampleRate, loopMode, startLoop, endLoop);
}

void PageEnvelope::enableEditor(bool isEnabled)
{
    foreach (Field field, _fields)
    {
        field.label->setFlags(isEnabled ? Qt::ItemIsEnabled : Qt::NoItemFlags);
        field.spinBox->setEnabled(isEnabled);
        field.resetButton->setEnabled(isEnabled);
    }
}

void PageEnvelope::stopSignals(bool isStopped)
{
    foreach (Field field, _fields)
        field.spinBox->blockSignals(isStopped);
}

void PageEnvelope::onFieldEdited()
{
    foreach (Field field, _fields)
    {
        if (field.spinBox == sender())
        {
            AttributeType champ = getAttribute(field.role);
            if (champ != champ_unknown && _currentIds.count() == 1)
                processEdit(champ, field.spinBox->value());
            return;
        }
    }
}

void PageEnvelope::onFieldResetClicked()
{
    foreach (Field field, _fields)
    {
        if (field.resetButton == sender())
        {
            AttributeType champ = getAttribute(field.role);
            if (champ != champ_unknown && _currentIds.count() == 1)
                processClear(champ);
            return;
        }
    }
}

void PageEnvelope::processEdit(AttributeType champ, double value)
{
    // Comparison of the stored values, the value displayed being possibly rounded
    // (the default cutoff, 19912.1 Hz, is displayed 19912 Hz and must not be considered as edited)
    bool isOverridden = true;
    double oldValue = computeValue(_currentIds[0], champ, isOverridden);
    AttributeValue val = Attribute::fromRealValue(champ, false, value);
    if (val.wValue != Attribute::fromRealValue(champ, false, oldValue).wValue)
    {
        _sf2->set(_currentIds[0], champ, val);
        _sf2->endEditing(_editingSource);
        populate();
    }
}

void PageEnvelope::processClear(AttributeType champ)
{
    if (_sf2->isSet(_currentIds[0], champ))
    {
        _sf2->reset(_currentIds[0], champ);
        _sf2->endEditing(_editingSource);
        populate();
    }
}

void PageEnvelope::onGraphValuesEdited(QList<int> valueTypes)
{
    // The values of the current edition replace the previous ones (one undo step at the end)
    _sf2->revertNewEditing();
    foreach (int index, _mainEnvelops.keys())
    {
        foreach (int valueType, valueTypes)
        {
            AttributeType champ = getAttribute(static_cast<Envelop::ValueType>(valueType));
            double value = _graphEnvelope->getValue(index, static_cast<Envelop::ValueType>(valueType));
            if (valueType == Envelop::SUSTAIN)
                value = (1. - value) * (_isVolume ? 144. : 100.);
            _sf2->set(_mainEnvelops[index], champ, Attribute::limit(champ, Attribute::fromRealValue(champ, false, value), false));
        }
    }

    stopSignals(true);
    fillEditor();
    stopSignals(false);
}

void PageEnvelope::onGraphEditionFinished()
{
    _sf2->endEditing(_editingSource);
    populate();
}

void PageEnvelope::onGraphEditionCancelled()
{
    _sf2->revertNewEditing();
    populate();
}

void PageEnvelope::onGraphResetRequested(QList<int> valueTypes)
{
    bool withChanges = false;
    foreach (EltID id, _mainEnvelops.values())
    {
        foreach (int valueType, valueTypes)
        {
            AttributeType champ = getAttribute(static_cast<Envelop::ValueType>(valueType));
            if (_sf2->isSet(id, champ))
            {
                _sf2->reset(id, champ);
                withChanges = true;
            }
        }
    }

    if (withChanges)
    {
        _sf2->endEditing(_editingSource);
        populate();
    }
}

void PageEnvelope::getRealLimits(AttributeType champ, double &min, double &max)
{
    int minValue, maxValue;
    Attribute::getLimit(champ, false, minValue, maxValue);
    AttributeValue value;
    value.shValue = static_cast<qint16>(minValue);
    min = Attribute::toRealValue(champ, false, value);
    value.shValue = static_cast<qint16>(maxValue);
    max = Attribute::toRealValue(champ, false, value);
}

AttributeType PageEnvelope::getLfoAttribute(int valueType)
{
    return getAttribute(valueType == GraphicsViewLfo::DELAY ? LFO_DELAY : LFO_FREQUENCY);
}

AttributeType PageEnvelope::getFilterAttribute(int valueType)
{
    return valueType == GraphicsViewFilter::CUTOFF ? champ_initialFilterFc : champ_initialFilterQ;
}

void PageEnvelope::onLfoValuesEdited(QList<int> valueTypes, QList<double> values)
{
    QList<AttributeType> champs;
    foreach (int valueType, valueTypes)
        champs << getLfoAttribute(valueType);
    processGraphEdit(champs, values);
}

void PageEnvelope::onLfoResetRequested(QList<int> valueTypes)
{
    QList<AttributeType> champs;
    foreach (int valueType, valueTypes)
        champs << getLfoAttribute(valueType);
    processGraphReset(champs);
}

void PageEnvelope::onFilterValuesEdited(QList<int> valueTypes, QList<double> values)
{
    QList<AttributeType> champs;
    foreach (int valueType, valueTypes)
        champs << getFilterAttribute(valueType);
    processGraphEdit(champs, values);
}

void PageEnvelope::onFilterResetRequested(QList<int> valueTypes)
{
    QList<AttributeType> champs;
    foreach (int valueType, valueTypes)
        champs << getFilterAttribute(valueType);
    processGraphReset(champs);
}

void PageEnvelope::processGraphEdit(QList<AttributeType> champs, QList<double> values)
{
    if (_currentIds.count() != 1)
        return;

    // The values of the current edition replace the previous ones (one undo step at the end)
    _sf2->revertNewEditing();
    for (int i = 0; i < champs.count(); i++)
        _sf2->set(_currentIds[0], champs[i], Attribute::limit(champs[i], Attribute::fromRealValue(champs[i], false, values[i]), false));

    stopSignals(true);
    fillEditor();
    stopSignals(false);
}

void PageEnvelope::processGraphReset(QList<AttributeType> champs)
{
    if (_currentIds.count() != 1)
        return;

    bool withChanges = false;
    foreach (AttributeType champ, champs)
    {
        if (_sf2->isSet(_currentIds[0], champ))
        {
            _sf2->reset(_currentIds[0], champ);
            withChanges = true;
        }
    }

    if (withChanges)
    {
        _sf2->endEditing(_editingSource);
        populate();
    }
}

void PageEnvelope::onEnvelopeTimeHovered(double time)
{
    _graphLfo->setTimeCursor(time);
    _graphFilter->setTime(time);
}

void PageEnvelope::onLfoTimeHovered(double time)
{
    _graphEnvelope->setTimeCursor(time);
    _graphFilter->setTime(time);
}

void PageEnvelope::onDisplayedRangeChanged(double offset, double range, double tickStep, double releaseTime)
{
    _graphLfo->setDisplayedRange(offset, range, tickStep, releaseTime);
    _graphFilter->setReleaseTime(releaseTime);
}
