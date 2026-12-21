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

#include "waitingtooldialog.h"
#include "ui_waitingtooldialog.h"
#include <QCloseEvent>

WaitingToolDialog::WaitingToolDialog(QString title, quint32 stepNumber, QWidget *parent) :
    DelayedDialog(parent),
    ui(new Ui::WaitingToolDialog),
    _stepNumber(stepNumber),
    _isCanceled(false)
{
    ui->setupUi(this);
    this->setWindowTitle(title);
    this->setWindowFlags((windowFlags() & ~Qt::WindowContextHelpButtonHint));
    this->setFixedWidth(350);

    // Progress bar
    ui->progressBar->setMinimum(0);
    this->setValue(0);
}

WaitingToolDialog::~WaitingToolDialog()
{
    delete ui;
}

void WaitingToolDialog::onDisplayExtended()
{
    // Nothing more to cancel
    ui->pushCancel->setEnabled(false);
}

void WaitingToolDialog::on_pushCancel_clicked()
{
    this->cancel();
}

void WaitingToolDialog::setValue(int value)
{
    if (_isCanceled)
        return;
    ui->progressBar->setMaximum(value == 0 ? 0 : static_cast<int>(_stepNumber));
    ui->progressBar->setValue(value);
}

void WaitingToolDialog::closeEvent(QCloseEvent *event)
{
    this->cancel();
    event->ignore();
}

void WaitingToolDialog::reject()
{
    this->cancel();
}

void WaitingToolDialog::cancel()
{
    if (_isCanceled || this->isFinished())
        return;

    ui->progressBar->setValue(0);
    ui->progressBar->setMaximum(0);
    ui->labelProcess->setText(tr("Canceling..."));
    _isCanceled = true;
    emit canceled();
}
