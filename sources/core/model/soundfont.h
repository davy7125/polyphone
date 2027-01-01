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

#ifndef SOUNDFONT_H
#define SOUNDFONT_H

#include "basetypes.h"
#include <QList>
#include <QMap>
#include <memory>
#include "indexedelementlist.h"
#include "isynthsoundfont.h"
class Smpl;
class InstPrst;
class Division;
class Soundfonts;
class QAbstractItemModel;
class TreeItem;
class TreeItemRoot;

class Soundfont: public ISynthSoundfont
{
public:
    Soundfont(EltID id);
    ~Soundfont() override;

    // Add, get or delete a sample
    int addSample();
    Smpl * getSample(int index);
    const IndexedElementList<Smpl *> & getSamples() { return _smpl; }
    bool deleteSample(int index);

    // Add, get or delete an instrument
    int addInstrument();
    InstPrst *getInstrument(int index);
    const IndexedElementList<InstPrst *> & getInstruments() { return _inst; }
    bool deleteInstrument(int index);

    // Add, get or delete a preset
    int addPreset();
    InstPrst * getPreset(int index);
    const IndexedElementList<InstPrst *> & getPresets() { return _prst; }
    bool deletePreset(int index);

    // True if at least one visible preset has a bank LSB: it is then written for all presets
    bool isBankLsbUsed() { return _bankLsbCount > 0; }
    void bankLsbChanged(bool isAdded); // Called when a preset begins or stops having one

    // Default modulators of the soundfont, used instead of the ones of the sf2 format if they are customized
    Division * getDefaultModulatorDivision() { return _defaultModulators; }
    void setCustomDefaultModulators(bool isCustom) { _customDefaultModulators = isCustom; }
    bool hasCustomDefaultModulators() { return _customDefaultModulators; }
    void setVelToFilterType(int type) { _velToFilterType = type; }

    // Tree model associated to the soundfont
    QAbstractItemModel * getModel() { return _model; }

    // ISynthSoundfont implementation
    SoundfontFormat getFormat() override { return _format; }
    ISynthSample * getSynthSample(int index) override;
    ISynthInstPrst * getSynthInstrument(int index) override;
    ISynthInstPrst * getSynthPreset(int index) override;
    int getInstrumentCount() override { return _inst.positionCount(); }
    ISynthInstPrst * getInstrumentAt(int position) override;
    int getPresetCount() override { return _prst.positionCount(); }
    ISynthInstPrst * getPresetAt(int position) override;
    ISynthZone * getDefaultModulators() override;
    int getVelToFilterType() override { return _velToFilterType; }
    const std::vector<SfeCurve> &getCurves() override { return *_curveLists.back(); }

    // Custom curves of the modulators (SFe), as a text for the undo
    void setCurves(QString text);
    static QString curvesToString(const std::vector<SfeCurve> &curves);

    // Name of a preset, an instrument or a sample, cut if it is too long for the format
    QString limitName(QString name) const;

    SoundfontFormat _format;

    // Doc: "max 255 characters except for "comments", ended by 1 or 2 \0 for an even number of bits"
    SfVersionTag _IFIL; // version of the Sound Font RIFF file     e.g. 2.01                                MANDATORY
    QString _ISNG; // Target Sound Engine                          e.g. "EMU8000"                           MANDATORY
    QString _INAM; // Sound Font Bank Name                         e.g. "General MIDI"                      MANDATORY
    QString _IROM; // Sound ROM Name                               e.g. "1MGM"
    SfVersionTag _IVER; // Sound ROM Version                       e.g. 2.08
    QString _ICRD; // Date of Creation of the Bank                 e.g. "July 15, 1997"
    QString _IENG; // Sound Designers and Engineers for the Bank   e.g. "John Q. Sounddesigner"
    QString _IPRD; // Product for which the Bank was intended      e.g. "SBAWE64 Gold"
    QString _ICOP; // Copyright message                            e.g. "Copyright (c) 1997 E-mu Systems, Inc."
    QString _ICMT; // Comments on the Bank                         e.g. "This is a comment"                           /!\  65,535 bits max
    QString _ISFT; // Soundfont tools used                         e.g. ":Preditor 2.00a:Vienna SF Studio 2.0:"

    QString _fileNameInitial; // File that is initially opened, updated after each save
    QString _fileNameForData; // sf2 file (_fileNameInitial or extraction of the initial file). The sounds are read from this file

    // Other
    int _numEdition;  // editing number that is saved
    quint16 _wBpsInit; // bit per sample found when opening the file (16, 24 or 0 if new)
    quint16 _wBpsSave; // bit per sample desired during save (16 or 24)
    QString _nameSort; // _INAM lowercase, no accent
    bool _extendedLimits; // The file has the xdta list, for more than 65535 divisions, parameters or modulators
    bool _isTemporary; // Loaded without tab (soundfont explorer)

private:
    EltID _id;
    IndexedElementList<Smpl *> _smpl;
    IndexedElementList<InstPrst *> _inst;
    IndexedElementList<InstPrst *> _prst;
    Division * _defaultModulators; // Not in the tree, only its modulators are used
    bool _customDefaultModulators;
    std::vector<std::unique_ptr<std::vector<SfeCurve>>> _curveLists; // The last one is used, the previous ones can still be played
    int _velToFilterType; // Found when the file is opened, not changed afterwards: the sound does not depend on the editing

    int _bankLsbCount; // Number of visible presets having a bank LSB

    QAbstractItemModel * _model;
    TreeItemRoot * _rootItem;
    TreeItem * _generalTreeItem;
    TreeItem * _sampleTreeItem;
    TreeItem * _instrumentTreeItem;
    TreeItem * _presetTreeItem;
};

#endif // SOUNDFONT_H
