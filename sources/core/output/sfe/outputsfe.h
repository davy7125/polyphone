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
#ifndef OUTPUTSFE_H
#define OUTPUTSFE_H

#include "abstractoutput.h"
#include "basetypes.h"
#include "sf2reader.h"
#include <QHash>
class QIODevice;

// Writing of an SFe 4.0 file (specification of spessasynth_sfe). The soundfont must be in this format, see SfeConversion.
// The samples whose audio has not been changed keep their container (WAV, Ogg Vorbis or FLAC), the others are written in FLAC.
class OutputSfe : public AbstractOutput
{
    Q_OBJECT

public:
    OutputSfe();

    // Software written in the file (ISFT), with the version writing this form of the format: our files can be recognized and
    // adapted if the specification changes. Do not replace it by the version of Polyphone.
    static const QString SOFTWARE;

    // Date in one of the two forms allowed in an SFe file (YYYY-MM-DD or YYYY-MM-DDThh:mm:ssZ), empty if it is not understood
    static QString toSfeDate(QString date);

protected slots:
    void processInternal(QString fileName, SoundfontManager * sm, bool &success, QString &error, int sf2Index, QMap<QString, QVariant> & options) override;

private:
    // Sample as it is written in the file
    struct StoredSample
    {
        int index; // In the soundfont
        Sf2Reader::ContainerInfo container;
        quint64 position; // In the smpl chunk
        quint32 size; // In bytes
        quint32 length; // Number of values
    };

    // Part of pdta and xdta for the presets or the instruments, without the headers of the chunks
    struct Level
    {
        QByteArray headers, bags, modulators, generators;
        QByteArray extendedHeaders, extendedBags, extendedModulators;
        quint32 bagCount = 0, generatorCount = 0, modulatorCount = 0;
    };

    QString write(QString fileName);
    QString writeSamples(QIODevice &file);
    QByteArray getInfo();
    QByteArray getPdta();
    Level getLevel(bool isPreset);
    void addZone(EltID id, EltID idGen, EltID idMod, const QHash<int, int> &childIndexes, Level &level);
    void addModulators(EltID idMod, QByteArray &records, QByteArray &extendedRecords, quint32 &count);
    void getSampleHeaders(QByteArray &pdta, QByteArray &xdta);
    void addChunk(QByteArray &data, const char * name, const QByteArray &content, const char * listType = nullptr) const;
    quint64 getMaxSampleSize();
    void updateSoundfont(QString fileName, quint64 smplPosition);

    SoundfontManager * _sm;
    int _sf2Index;
    bool _is64Bits; // 64-bit sizes of the chunks (RIFS)
    QList<StoredSample> _samples;
    QHash<int, int> _sampleIndexes, _instrumentIndexes; // Indexes in the soundfont => in the file
};

#endif // OUTPUTSFE_H
