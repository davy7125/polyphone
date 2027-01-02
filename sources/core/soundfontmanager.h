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

#ifndef SOUNDFONTMANAGER_H
#define SOUNDFONTMANAGER_H

#include "sound.h"
#include "basetypes.h"
#include <QMap>
#include <QObject>
class Action;
class ActionManager;
class Soundfonts;
class Division;
class QAbstractItemModel;
class SoloManager;

class SoundfontManager : public QObject
{
    Q_OBJECT

public:
    static SoundfontManager * getInstance();
    static void kill();
    ~SoundfontManager() override;
    QAbstractItemModel * getModel(int indexSf2);

    // Add / delete data
    int add(EltID id);
    void remove(EltID id, int *message = nullptr);

    // Get / set properties
    bool isSet(EltID id, AttributeType champ);
    AttributeValue get(EltID id, AttributeType champ);
    QString getQstr(EltID id, AttributeType champ);
    Sound * getSound(EltID id);
    QVector<float> getDataFloat(EltID idSmpl);
    int set(EltID id, AttributeType champ, AttributeValue value);
    int set(EltID id, AttributeType champ, QString qStr);
    int setData(EltID idSmpl, QVector<float> data);
    int setRawData(EltID idSmpl, QByteArray data, qint64 containerLength = -1); // See Sound::getContainerLength
    void reset(EltID id, AttributeType champ);
    void simplify(EltID id, AttributeType champ);

    // Brother index list of ID (id included)
    QList<int> getSiblings(EltID &id);

    // Action management
    void endEditing(QString editingSource);
    void clearNewEditing(); // Keep the changes but don't make an undo
    void revertNewEditing(); // Does not keep the changes
    bool isUndoable(int indexSf2);
    bool isRedoable(int indexSf2);
    void undo(int indexSf2);
    void redo(int indexSf2);

    // Version management
    void markAsSaved(int indexSf2);
    bool isEdited(int indexSf2);

    // Soundfonts loaded without tab by the soundfont explorer (scan, elements played), hidden in the lists of open
    // soundfonts. A temporary soundfont becomes a regular one when a tab is opened with it.
    void setTemporary(int indexSf2, bool isTemporary);
    bool isTemporary(int indexSf2);

    // Find if an ID is valid (allowing or not browing in hidden ID, not allowed by default)
    bool isValid(EltID &id, bool acceptHidden = false, bool justCheckParentLevel = false);

    // Availability of banks / presets
    void firstAvailablePresetBank(EltID id, int &nBank, int &nPreset);
    int closestAvailablePreset(EltID id, quint16 wBank, quint16 wPreset);
    bool isAvailable(EltID id, quint16 wBank, quint16 wPreset);

    // True if at least one preset of the soundfont has a bank LSB (upper byte of champ_wBank)
    bool isBankLsbUsed(EltID id);

    // Access to the solo manager
    SoloManager * solo() { return _solo; }

    // Create a notification about a new soundfont that has been loaded
    void emitNewSoundfontLoaded(int sf2Index) { emit this->soundfontLoaded(sf2Index); }

    // Get the division order
    // Sort type: 0: key, 1: velocity, 2: name
    // Result:
    // * -1 if id1 should be before id2,
    // * 0 if equals,
    // * 1 if id1 should be after id2
    int sortDivisions(EltID id1, EltID id2, int sortType);

    // Get all data + mutex (for the synth)
    Soundfonts * getSoundfonts() { return _soundfonts; }
    QRecursiveMutex * getMutex() { return &_mutex; }

    // Load all samples in RAM
    void loadAllSamples(int sf2Index);

    // Set the soundfont version 3.00 (compression allowed, 16 bits) or 2.04 (no compression) if needed
    void setSoundfontVersion(int sf2Index, bool isSf3);
    SoundfontFormat getFormat(int sf2Index);

    // Set the version of the sf2 format (champ_IFIL) and the format, sf2 or sf3 (champ_format). When the version 2.00 is left, the default modulator "velocity to
    // filter cutoff", which doesn't exist in this version, is disabled in the instruments: the sound does not change when
    // the file is opened again.
    void setFormatVersion(int sf2Index, quint16 major, quint16 minor);

    // Default modulators of a soundfont (elementSf2Mod, saved in a DMOD chunk). A soundfont has its own list once it is
    // customized, starting with the default modulators of the sf2 format. Otherwise the list is empty and the default
    // modulators of the sf2 format apply.
    void customizeDefaultModulators(int sf2Index, bool isCustom);

    // Default modulators applying in a soundfont: its own list or the one of the sf2 format
    QList<ModulatorData> getDefaultModulators(int sf2Index);

    // Type of the velocity to filter cutoff among the default modulators of the sf2 format: the one chosen in the
    // settings or the one of the soundfont (VelToFilterType, never VEL_TO_FILTER_AUTO)
    int getVelToFilterType(int sf2Index);

    // Own default modulators of a soundfont moved to the global division of all instruments, the default modulators of
    // the sf2 format applying again. The sound does not change, in every version of the format (velocity to filter
    // cutoff of the version 2.01, 2.04 or none): the file plays the same without reading the DMOD chunk.
    void moveDefaultModulatorsToInstruments(int sf2Index);

    // Modulators having the same amount in the global division of all instruments moved to the default modulators of
    // the soundfont (its own list, created if needed, a modulator with an amount of 0 removing a default modulator).
    // The sound does not change. Return the number of modulators moved.
    int groupCommonModulatorsAsDefaults(int sf2Index);

    // Modulators to add to the global division of an instrument moving from a soundfont whose default modulators are
    // sourceDefaults to a soundfont whose default modulators are destDefaults, so that it sounds the same.
    // globalModulators: modulators already in its global division
    static QList<ModulatorData> getDefaultModulatorCompensation(const QList<ModulatorData> &sourceDefaults,
                                                                const QList<ModulatorData> &destDefaults,
                                                                const QList<ModulatorData> &globalModulators);

    // Read a modulator, or add one after the others (type elementInstMod, elementPrstMod, elementInstSmplMod,
    // elementPrstInstMod or elementSf2Mod), returning the index of the new modulator
    ModulatorData getModulator(EltID idMod);
    int addModulator(EltID idMod, const ModulatorData &modulator);
    void setModulatorExtension(EltID idMod, const ModulatorData::Extension &extension); // Curves (SFe)

    // Copy all modulators of an element after the ones of another element (same types as above), the links being adapted
    // to the new indexes. A modulator linked to a missing modulator has no effect in the copy (see disconnectModulator).
    void copyModulators(EltID idModFrom, EltID idModTo);

    // Adapt the curves of a modulator coming from another soundfont, both being in the SFe format: same curves in the destination, that
    // are possibly added
    void copyCurves(int sf2Source, int sf2Dest, ModulatorData &modulator);

    // Remove the link of a modulator, its target being not available anymore: the destination is the first one and the
    // amount is 0, so that another parameter is not modulated instead
    void disconnectModulator(EltID idMod);

    // Find the samples identical to a previous one (configuration and data), stereo samples being compared by pairs
    // Result: index of each duplicated sample => index of the identical sample immediately before
    QMap<int, int> getDuplicateSamples(int sf2Index);

signals:
    // Emitted when a group of actions is finished
    // "editingSource" can be:
    //   * command:{command name} (for instance "command:undo", "command:redo", "command:display", "command:selection")
    //   * tool:{tool kind}:{tool name}
    //   * page:{page name}
    void editingDone(QString editingSource, QList<int> sf2Indexes);

    // Emitted when a new soundfont is loaded
    void soundfontLoaded(int indexSf2);

    // Emitted when a soundfont is closed
    void soundfontClosed(int indexSf2);

    // Emitted when a key range or a rootkey changed, useful for calling "customizeKeyboard" in editor.h
    void parameterForCustomizingKeyboardChanged();

    // Emitted when an error occurred
    void errorEncountered(QString text);

private slots:
    void onDropId(EltID id);

private:
    Division * getDivision(EltID id); // Division or global division, null if it does not exist
    SoundfontManager();

    /// Display the element ID
    int display(EltID id);

    /// Delete or hide the element id. Error if the element is used by another
    int remove(EltID id, bool permanently, bool storeAction, int *message = nullptr);

    /// Clear parameters
    void supprGenAndStore(EltID id, int storeAction);

    QList<int> undo(QList<Action *> actions);

    /// Modulators added to the global division of the instruments so that they sound the same once the current default
    /// modulators are replaced by the ones of the sf2 format, for each type of velocity to filter cutoff given
    void addDefaultModulatorCompensation(int sf2Index, const QList<int> &velToFilterTypes);

    // Division order
    int compareKey(EltID idDiv1, EltID idDiv2);
    int compareVelocity(EltID idDiv1, EltID idDiv2);
    int compareName(EltID idDiv1, EltID idDiv2);

    static SoundfontManager * s_instance;
    Soundfonts * _soundfonts;
    ActionManager * _undoRedo;
    QRecursiveMutex _mutex;
    SoloManager * _solo;

    bool _parameterForCustomizingKeyboardChanged;
};

#endif // SOUNDFONTMANAGER_H
