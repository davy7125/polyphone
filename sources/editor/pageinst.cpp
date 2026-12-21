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

#include "pageinst.h"
#include "ui_pageinst.h"
#include <QProgressDialog>
#include <QInputDialog>
#include <QMenu>
#include <qmath.h>
#include "contextmanager.h"
#include "modulatorsplitter.h"


PageInst::PageInst(QWidget *parent) :
    PageTable(false, parent),
    ui(new Ui::PageInst)
{
    ui->setupUi(this);

    _table = ui->tableInst;
    _modulatorEditor = ui->modulatorEditor;

    connect(this->_table, SIGNAL(actionBegin()), this, SLOT(actionBegin()));
    connect(this->_table, SIGNAL(actionFinished()), this, SLOT(actionFinished()));
    connect(this->_table, SIGNAL(openElement(EltID)), this, SLOT(onOpenElement(EltID)));
    connect(ui->modulatorEditor, SIGNAL(attributesSelected(QList<AttributeType>)), this, SLOT(onModSelectionChanged(QList<AttributeType>)));

    // QSplitter for being able to resize the modulator area
    ModulatorSplitter * splitter = new ModulatorSplitter(this, ui->tableInst, ui->modulatorEditor, false);
    QVBoxLayout * layout = dynamic_cast<QVBoxLayout *>(ui->verticalLayout);
    layout->addWidget(splitter);
}

PageInst::~PageInst()
{
    delete ui;
}

// TableWidgetInst
TableWidgetInst::TableWidgetInst(QWidget *parent) : TableWidget(parent)
{
    // Rows in their display order, by group
    TableRowGroups groups;
    groups << qMakePair(TableRow::GROUP_GENERAL, QList<AttributeType>()
                        << champ_keyRange << champ_velRange << champ_initialAttenuation << champ_pan << champ_sampleModes)
           << qMakePair(TableRow::GROUP_TUNING, QList<AttributeType>()
                        << champ_byOriginalPitch << champ_overridingRootKey << champ_coarseTune << champ_fineTune
                        << champ_scaleTuning)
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
                        << champ_exclusiveClass << champ_chorusEffectsSend << champ_reverbEffectsSend
                        << champ_keynum << champ_velocity)
           << qMakePair(TableRow::GROUP_SAMPLE, QList<AttributeType>()
                        << champ_dwLength << champ_startAddrsOffset << champ_endAddrsOffset
                        << champ_dwStartLoop << champ_startloopAddrsOffset << champ_endloopAddrsOffset);
    this->setRows(groups, false);
    this->setRowLabel(champ_dwStartLoop, tr("Loop"));

    // Unit warning
    int row = this->getRow(champ_initialAttenuation);
    this->verticalHeaderItem(row)->setToolTip(tr("Values on this row are expressed in real dB.\nOther soundfont editors might display other units."));
    this->verticalHeaderItem(row)->setData(Qt::DecorationRole,
                                           ContextManager::theme()->getColoredSvg(":/icons/info.svg", QSize(12, 12),
                                                                                  ThemeManager::HIGHLIGHTED_BACKGROUND));
}

TableWidgetInst::~TableWidgetInst() {}

bool TableWidgetInst::isInstrumentLevel()
{
    return true;
}
