/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2026 Davy Triponney                                **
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
**             Date: 02.01.2027                                           **
***************************************************************************/
#ifndef SFECONVERSION_H
#define SFECONVERSION_H

#include <QCoreApplication>
#include <QMap>
#include <QSet>
#include <QStringList>
#include "basetypes.h"
#include "sfecurve.h"
class SoundfontManager;

// Conversion of an open soundfont between the formats sf2 / sf3 and SFe (sections 9.1 and 9.2 of the specification of SFe:
// preserving or extended conversion). The soundfont sounds as close as possible to the original one, and the changes can be undone.
class SfeConversion
{
    Q_DECLARE_TR_FUNCTIONS(SfeConversion)

public:
    explicit SfeConversion(SoundfontManager * sm);

    // From sf2 or sf3 to SFe. The default modulators are the ones with which the soundfont is played. If isExtended is true, they
    // are the ones of SFe instead: more controllers, and louder reverb and chorus (the sound changes).
    void convertToSfe(int sf2Index, bool isExtended);

    // From SFe to sf2 or sf3
    void convertFromSfe(int sf2Index, bool isSf3);

    // Changes before an export in another format, that reads the other parameters of the SFe soundfont itself: the soundfont is then
    // neither in the SFe format nor in the sf2 format, it must not be used for anything else. The gain is kept for a dls file. For an sfz
    // file, only the samples are changed (limited to the maximum, or silent if they cannot be read).
    void convertForDls(int sf2Index);
    void convertForSfz(int sf2Index);

    // What the last conversion has lost or changed, a sentence for each kind, empty if there is nothing
    const QStringList &getLosses() const { return _losses; }

    // An instrument or a preset has been copied from a soundfont in another format: its divisions are converted
    void convertCopy(EltID idElement, int sourceIndex);

    // Default modulators of a soundfont as they are once it is converted to another format, the curves being the ones of the
    // soundfont
    QList<ModulatorData> getDefaultModulators(int sf2Index, SoundfontFormat format);

    // Bank of a preset in another format: the drums of the sf2 format have one bank, 128
    static quint16 convertBank(quint16 bank, SoundfontFormat sourceFormat, SoundfontFormat destFormat);

    // Replace the default modulators of a soundfont
    void setDefaultModulators(int sf2Index, const QList<ModulatorData> &modulators);

    // Default modulators of the SFe format, and their curves (the number of the first one being firstCurve)
    static QList<ModulatorData> getSfeDefaultModulators(quint32 firstCurve);
    static std::vector<SfeCurve> getSfeDefaultCurves();

    // Name of a generator of SFe in the specification
    static QString getGeneratorName(int generator);

private:
    // Modulators of a division or of the soundfont once they are converted
    struct ModulatorConversion
    {
        QList<ModulatorData> converted; // Same number and same order as the original ones
        QList<bool> isRemoved;
        QList<ModulatorData> added;
        QList<ModulatorData> active; // The ones of the original list that apply, with the ones of the levels below (from SFe)
    };
    ModulatorConversion convertModulatorsToSfe(const QList<ModulatorData> &modulators, const QList<ModulatorData> &lowerModulators, bool isExtended);
    ModulatorConversion convertModulatorsFromSfe(const QList<ModulatorData> &modulators, bool isPreset,
                                                 const QList<ModulatorData> &inheritedModulators, const std::vector<SfeCurve> &curves);
    static QList<ModulatorData> getResult(const ModulatorConversion &conversion);

    // Ids of the global division of an instrument or a preset, then of its divisions
    QList<EltID> getDivisions(EltID idElement);
    static EltID getModulatorId(EltID idDivision);
    static EltID getGeneratorId(EltID idDivision);
    QList<ModulatorData> getModulators(EltID idMod);
    void applyConversion(EltID idMod, const QList<ModulatorData> &modulators, const ModulatorConversion &conversion);
    void set(EltID id, AttributeType champ, qint16 value);

    // Modulation wheel to the pitch of an LFO, which depends on the modulation depth range in an SFe file
    static bool isVibrato(const ModulatorData &modulator, bool isSfe);
    static ModulatorData toSfeVibrato(ModulatorData modulator);
    static int fromSfeVibrato(int amount);

    // Modulators without effect in an sf2 file, but whose values have a meaning in an SFe file
    static bool isOnlyInSfe(const ModulatorData &modulator);

    // Modulators of the effect sends having their usual form, and their amount in an extended conversion
    static bool isDefaultSend(const ModulatorData &modulator);
    static qint16 toSfeSend(qint16 amount) { return static_cast<qint16>(qBound(-32768, 5 * amount, 1000)); }

    void convertInfoToSfe();
    void convertSamplesToSfe();
    void convertElementToSfe(EltID idElement, const QList<ModulatorData> &defaultModulators, bool isExtended, bool hasOwnDefaults);
    void convertGeneratorsToSfe(EltID idDivision, bool isPreset);

    void convertElementsFromSfe();
    void convertSamplesFromSfe(bool isSf3);
    void convertPresetsFromSfe();
    void convertElementFromSfe(EltID idElement, const QList<ModulatorData> &defaultModulators, const std::vector<SfeCurve> &curves);
    void removeIgnoredDivisions();
    bool removeIgnoredDivisions(EltID idElement, const QSet<int> &removedInstruments); // True if no division is left
    void convertGeneratorsFromSfe(EltID idDivision);
    void resetLosses();

    void addLoss(QString text) { _losses << text; }
    void addElementLosses(QString format);
    void addSampleLoss(QString text, const QStringList &names);

    SoundfontManager * _sm;
    int _sf2Index;
    QStringList _losses;
    bool _isGainKept;
    QMap<int, int> _lostGenerators; // Number of divisions for each generator
    int _lostModulators, _lostCurves, _alternatingLoops, _ignoredDivisions, _unknownGenerators;
};

#endif // SFECONVERSION_H
