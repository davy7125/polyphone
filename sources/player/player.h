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

#ifndef PLAYER_H
#define PLAYER_H

#include <QItemSelection>
#include <QMap>
#include "soundfonttab.h"
#include "basetypes.h"
class AbstractInputParser;
class PlayerOptions;
class Synth;

namespace Ui {
class Player;
}

class Player : public SoundfontTab
{
    Q_OBJECT

public:
    Player(PlayerOptions * playerOptions, QWidget * parent = nullptr);
    ~Player();

    // MIDI signals
    bool processKey(int channel, int key, int vel) override;
    bool processProgramChanged(int channel, quint16 bank, quint8 preset) override;

    static void updateRecorderButtonsState(bool isChecked);
    static void updateMidiPlayerButtonsState(bool isChecked);

protected:
    void tabInitializing(QString filename) override;
    void tabInError(QString errorMessage) override;
    void tabInitialized(int indexSf2) override;
    void tabUpdate(QString editingSource) override;
    QString getTabTitlePrefix() override;

private slots:
    void onBankSelectionChanged(QItemSelection selected, QItemSelection deselected);
    void onPresetSelectionChanged(QItemSelection selected, QItemSelection deselected);
    void on_comboChannel_currentIndexChanged(int index);
    void on_comboMultipleSelection_currentIndexChanged(int index);
    void on_comboSelectionByKeys_currentIndexChanged(int index);
    void on_pushShowRecorder_clicked();
    void on_pushShowMidiPlayer_clicked();

    void on_pushPanic_clicked();

private:
    void customizeKeyboard();
    void scanPreset(EltID presetId, bool * keys);
    QVector<bool> getEnabledKeysForInstrument(EltID idInst);
    void stopPresetKey(EltID presetId, int key);

    Ui::Player *ui;
    PlayerOptions * _playerOptions;
    Synth * _synth;
    bool _initializing;
    int _currentSoundfontId;
    QList<EltID> _currentIds;
    QMap<int, int> _bankPositionByBankNumber; // Numbers on 16 bits, with the LSB in the upper byte
    int _presetPositionByPresetNumber[128];
    int _currentKeyVelocities[128];
    QMap<int, QVector<bool> > _rangeByInst;

    static QList<Player *> s_instances;
    static bool s_recorderOpen;
    static bool s_midiPlayerOpen;
};

#endif // PLAYER_H
