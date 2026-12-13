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

#ifndef RUNNABLEMERGER_H
#define RUNNABLEMERGER_H

#include <QRunnable>
#include <QList>
#include "basetypes.h"
class ToolMergeSamples;
class Soundfont;
class InstPrst;
class Division;
class Smpl;
class Voice;
class VoiceContext;

class RunnableMerger: public QRunnable
{
public:
    // The context gives the settings of the voices (tuning, values of the MIDI controllers, default modulators)
    RunnableMerger(ToolMergeSamples * tool, const VoiceContext * context, EltID idPrst, quint32 key, quint32 minKey,
                   bool loop, bool stereo, quint32 sustainDuration, quint32 releaseDuration);
    ~RunnableMerger() override;
    void run() override;

private:
    // Voices triggered by the key, prepared while the soundfonts are locked
    void preparePrst(QList<Voice *> &voices, Soundfont * soundfont, InstPrst * prst);
    void prepareInst(QList<Voice *> &voices, Soundfont * soundfont, InstPrst * prst, Division * prstDiv, InstPrst * inst);
    void prepareSmpl(QList<Voice *> &voices, Soundfont * soundfont, InstPrst * prst, Division * prstDiv, InstPrst * inst, Division * instDiv, Smpl * smpl);

    // Computation of a voice added to the sound, without lock
    void play(float * dataR, float * dataL, Voice * voice);
    bool isCanceled() const;

    static quint32 SAMPLE_RATE; // In samples per second
    static quint32 BUFFER_LENGTH;

    ToolMergeSamples * _tool;
    const VoiceContext * _context;
    EltID _idPrst;
    quint32 _key, _minKey;
    bool _loop;
    bool _stereo;
    quint32 _sustainDuration;
    quint32 _releaseDuration;
};

#endif // RUNNABLEMERGER_H
