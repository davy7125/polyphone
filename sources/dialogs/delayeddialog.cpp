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

#include "delayeddialog.h"
#include <QTimer>

// No dialog for a process shorter than this
const int DelayedDialog::SHOW_DELAY_MS = 300;

// Once displayed, the dialog stays at least this time: it doesn't flash, and the window manager has the time to map it
// (GNOME displays a wait cursor for 15 s when a window is destroyed before being mapped, the activation of the window
// staying pending)
const int DelayedDialog::MINIMUM_DISPLAY_MS = 500;

DelayedDialog::DelayedDialog(QWidget *parent) : QDialog(parent),
    _isFinished(false),
    _blocker(nullptr)
{
    this->setWindowModality(Qt::WindowModal);
}

DelayedDialog::~DelayedDialog()
{
    delete _blocker;
}

void DelayedDialog::start()
{
    // Until the dialog appears, the parent is blocked by a modal window that is not displayed (Qt handles it as a
    // native dialog), the user input being then ignored as with the dialog
    _blocker = new QWidget(this->parentWidget(), Qt::Window);
    _blocker->setAttribute(Qt::WA_DontShowOnScreen);
    _blocker->setWindowModality(Qt::WindowModal);
    _blocker->show();

    QTimer::singleShot(SHOW_DELAY_MS, this, SLOT(onShowDelayElapsed()));
}

void DelayedDialog::onShowDelayElapsed()
{
    if (_isFinished)
        return;

    // The dialog replaces the invisible window (no event is processed in between)
    delete _blocker;
    _blocker = nullptr;
    this->show();
    _displayTime.start();
}

void DelayedDialog::finish(QObject * context, std::function<void()> onClosed)
{
    if (_isFinished)
        return;
    _isFinished = true;
    if (context != nullptr && onClosed)
        connect(this, &DelayedDialog::closed, context, onClosed);

    if (_displayTime.isValid())
    {
        // Displayed: closed when it has been visible long enough
        onDisplayExtended();
        qint64 remainingTime = qMax<qint64>(0, MINIMUM_DISPLAY_MS - _displayTime.elapsed());
        QTimer::singleShot(static_cast<int>(remainingTime), this, SLOT(onDisplayTimeElapsed()));
    }
    else
        onDisplayTimeElapsed(); // Not displayed yet: closed at once
}

void DelayedDialog::onDisplayTimeElapsed()
{
    delete _blocker;
    _blocker = nullptr;
    this->hide();
    emit closed();
    this->deleteLater();
}
