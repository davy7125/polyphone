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

#include "pageprst.h"
#include "ui_pageprst.h"
#include "contextmanager.h"
#include <QMenu>
#include "modulatorsplitter.h"

// Constructeur, destructeur
PagePrst::PagePrst(QWidget *parent) :
    PageTable(true, parent),
    ui(new Ui::PagePrst)
{
    ui->setupUi(this);

    _table = ui->tablePrst;
    _modulatorEditor = ui->modulatorEditor;

    connect(this->_table, SIGNAL(actionBegin()), this, SLOT(actionBegin()));
    connect(this->_table, SIGNAL(actionFinished()), this, SLOT(actionFinished()));
    connect(this->_table, SIGNAL(openElement(EltID)), this, SLOT(onOpenElement(EltID)));
    connect(ui->modulatorEditor, SIGNAL(attributesSelected(QList<AttributeType>)), this, SLOT(onModSelectionChanged(QList<AttributeType>)));

    // QSplitter for being able to resize the modulator area
    ModulatorSplitter * splitter = new ModulatorSplitter(this, ui->tablePrst, ui->modulatorEditor, true);
    QVBoxLayout * layout = dynamic_cast<QVBoxLayout *>(ui->verticalLayout);
    layout->addWidget(splitter);
}

PagePrst::~PagePrst()
{
    delete ui;
}

// TableWidgetPrst
TableWidgetPrst::TableWidgetPrst(QWidget *parent) : TableWidget(parent)
{
    // Rows in their display order, by group
    TableRowGroups groups;
    groups << qMakePair(TableRow::GROUP_GENERAL, QList<AttributeType>()
                        << champ_keyRange << champ_velRange << champ_initialAttenuation << champ_pan)
           << qMakePair(TableRow::GROUP_TUNING, QList<AttributeType>()
                        << champ_coarseTune << champ_fineTune << champ_scaleTuning)
           << qMakePair(TableRow::GROUP_FILTER, QList<AttributeType>()
                        << champ_initialFilterFc << champ_initialFilterQ)
           << qMakePair(TableRow::GROUP_VOLUME_ENVELOPE, QList<AttributeType>()
                        << champ_delayVolEnv << champ_attackVolEnv << champ_holdVolEnv << champ_decayVolEnv
                        << champ_sustainVolEnv << champ_releaseVolEnv << champ_keynumToVolEnvHold << champ_keynumToVolEnvDecay)
           << qMakePair(TableRow::GROUP_MODULATION_ENVELOPE, QList<AttributeType>()
                        << champ_delayModEnv << champ_attackModEnv << champ_holdModEnv << champ_decayModEnv
                        << champ_sustainModEnv << champ_releaseModEnv << champ_modEnvToPitch << champ_modEnvToFilterFc
                        << champ_keynumToModEnvHold << champ_keynumToModEnvDecay)
           << qMakePair(TableRow::GROUP_LFOS, QList<AttributeType>()
                        << champ_delayModLFO << champ_freqModLFO << champ_modLfoToPitch << champ_modLfoToFilterFc
                        << champ_modLfoToVolume << champ_delayVibLFO << champ_freqVibLFO << champ_vibLfoToPitch)
           << qMakePair(TableRow::GROUP_OTHER, QList<AttributeType>()
                        << champ_chorusEffectsSend << champ_reverbEffectsSend);
    this->setRows(groups, true);

    // Unit warning
    int row = this->getRow(champ_initialAttenuation);
    this->verticalHeaderItem(row)->setToolTip(tr("Values on this row are expressed in real dB.\nOther soundfont editors might display other units."));
    this->verticalHeaderItem(row)->setData(Qt::DecorationRole,
                                           ContextManager::theme()->getColoredSvg(":/icons/info.svg", QSize(12, 12),
                                                                                  ThemeManager::HIGHLIGHTED_BACKGROUND));
}

TableWidgetPrst::~TableWidgetPrst() {}

bool TableWidgetPrst::isInstrumentLevel()
{
    return false;
}
