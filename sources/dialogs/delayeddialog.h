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

#ifndef DELAYEDDIALOG_H
#define DELAYEDDIALOG_H

#include <QDialog>
#include <QElapsedTimer>
#include <functional>

// Modal dialog during a process (progress, cancelation)
// The parent window is blocked from the start, the dialog appearing only if the process lasts so that a short process
// doesn't make it flash
class DelayedDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DelayedDialog(QWidget *parent = nullptr);
    ~DelayedDialog() override;

    // Start of the process, instead of show()
    void start();

    // End of the process: the dialog is closed at once if it didn't appear, otherwise once it has been displayed long
    // enough; "onClosed" is then possibly called (unless "context" has been deleted) and the dialog deletes itself, the
    // pointer must not be used anymore after this call
    void finish(QObject * context = nullptr, std::function<void()> onClosed = nullptr);

signals:
    void closed();

protected:
    bool isFinished() const { return _isFinished; }

    // Called when the process is finished while the dialog stays displayed a little longer
    virtual void onDisplayExtended() {}

private slots:
    void onShowDelayElapsed();
    void onDisplayTimeElapsed();

private:
    static const int SHOW_DELAY_MS;
    static const int MINIMUM_DISPLAY_MS;

    bool _isFinished;
    QWidget * _blocker; // Invisible window blocking the parent until the dialog appears
    QElapsedTimer _displayTime; // Started when the dialog appears
};

#endif // DELAYEDDIALOG_H
