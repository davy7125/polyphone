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

#ifndef DIALOGKEYBOARD_H
#define DIALOGKEYBOARD_H

#include <QDialog>
#include <QTimer>
#include "imidilistener.h"
#include "tab.h"
#include "keyboarddisplaycontent.h"
class PianoKeybdCustom;
class ControllerArea;
class PeakMeter;

namespace Ui {
class DialogKeyboard;
}

class DialogKeyboard : public QDialog, public IMidiListener
{
    Q_OBJECT

public:
    explicit DialogKeyboard(QWidget *parent = nullptr);
    ~DialogKeyboard() override;
    void updateState(bool isOn) { _stateUpdate = isOn; }

    // Focus on the keyboard and animate with a glow effect
    void glow();

    // Keyboard
    PianoKeybdCustom * getKeyboard();

    // Element played and navigation possibilities, displayed below the banner
    void setDisplayContent(const KeyboardDisplayContent &content);

    // Reaction to MIDI signals
    bool processKey(int channel, int key, int vel) override;
    bool processPolyPressureChanged(int channel, int key, int pressure) override;

signals:
    void processKeyMainThread(int channel, int key, int vel);

    // Previous / next element or file asked with the buttons of the display or Page Up / Page Down (Shift for the files)
    void navigationRequested(Tab::TabAction action);

protected:
    void showEvent(QShowEvent * event) override;
    void hideEvent(QHideEvent * event) override;
    void keyPressEvent(QKeyEvent * event) override;
    void resizeEvent(QResizeEvent * event) override;
    void changeEvent(QEvent * event) override;
    bool eventFilter(QObject * watched, QEvent * event) override;

private slots:
    void onProcessKeyMainThread(int channel, int key, int vel);
    void on_comboType_currentIndexChanged(int index);
    void onMouseHover(int key, int vel);
    void onLevelMeterToggled(bool checked);
    void onLevelMeterTimeout();
    void onTemperamentToggled(bool checked);
    void onControllersToggled(bool checked);
    void onEffectsToggled(bool checked);

private:
    void displayKeyInfo();
    void updateAreaVisibility();
    void updateLevelMeter();
    void adjustHeight();
    void followKeyboardRatio();
    int getHeightForWidth(int width);

    Ui::DialogKeyboard *ui;
    QList<QPair<int, QPair<int, int> > > _triggeredKeys; // velocity and aftertouch by key
    bool _stateUpdate;
    PeakMeter * _peakMeter;
    QTimer _levelMeterTimer;
};

#endif // DIALOGKEYBOARD_H
