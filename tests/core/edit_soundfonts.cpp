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
// Editions, conversions and undo of soundfonts in the formats sf2, sf3 and SFe, with what is written in the files.
// Usage: edit_soundfonts <working directory> <sf2 file> <sf3 file> <SFe file>

#include <QCoreApplication>
#include <QDir>
#include <cstdio>
#include "abstractinputparser.h"
#include "abstractoutput.h"
#include "duplicator.h"
#include "inputfactory.h"
#include "outputfactory.h"
#include "samplecontainer.h"
#include "sfeconversion.h"
#include "soundfontmanager.h"

static int s_failures = 0;

static void check(bool isValid, QString text)
{
    printf("%s %s\n", isValid ? "OK     " : "FAILED ", text.toUtf8().constData());
    fflush(stdout);
    if (!isValid)
        s_failures++;
}

static int open(QString path)
{
    AbstractInputParser * input = InputFactory::getInput(path);
    input->process(false);
    int index = input->isSuccess() ? input->getSf2Index() : -1;
    if (index == -1)
        check(false, "open " + path + ": " + input->getError());
    delete input;
    return index;
}

static bool save(int sf2Index, QString path, int quality = -1)
{
    AbstractOutput * output = OutputFactory::getOutput(path);
    if (quality >= 0)
        output->setOption("quality", quality);
    output->process(sf2Index, false);
    bool success = output->isSuccess();
    if (!success)
        printf("        %s\n", output->getError().toUtf8().constData());
    delete output;
    return success;
}

static void close(int sf2Index)
{
    SoundfontManager::getInstance()->remove(EltID(elementSf2, sf2Index));
}

static QByteArray read(QString path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// Containers or raw data of all samples of a file, and their audio
struct Content
{
    QList<Sf2Reader::ContainerType> types;
    QList<QByteArray> containers;
    QList<QVector<float>> audio;
};

static Content readContent(QString path)
{
    // Of a copy, a file being never opened twice
    const QString copyPath = QDir::temp().filePath(QString("polyphone_%1.%2").arg(QCoreApplication::applicationPid()).arg(QFileInfo(path).suffix()));
    QFile::remove(copyPath);
    QFile::copy(path, copyPath);
    Content content;
    int sf2Index = open(copyPath);
    if (sf2Index == -1)
        return content;
    SoundfontManager * sm = SoundfontManager::getInstance();
    EltID id(elementSmpl, sf2Index);
    foreach (int i, sm->getSiblings(id))
    {
        id.indexElt = i;
        content.types << sm->getSound(id)->getContainer().type;
        content.containers << sm->getSound(id)->readRawData();
        content.audio << sm->getSound(id)->getDataFloat(false);
    }
    close(sf2Index);
    QFile::remove(copyPath);
    return content;
}

static float getDifference(const QVector<float> &data1, const QVector<float> &data2)
{
    if (data1.size() != data2.size())
        return 1000.0f;
    float difference = 0.0f;
    for (int i = 0; i < data1.size(); i++)
        difference = qMax(difference, qAbs(data1[i] - data2[i]));
    return difference;
}

// Samples of an SFe file: containers kept, audio changed, undo before and after a save
static void testSfeSamples(QString sfePath, QDir dir)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    const Content original = readContent(sfePath);
    const QString path = dir.filePath("edited.sfe");
    int sf2Index = open(sfePath);
    EltID id(elementSmpl, sf2Index, 0);
    Sound * sound = sm->getSound(id);

    // Everything but the audio
    AttributeValue value;
    value.dwValue = 12345;
    sm->set(id, champ_dwSampleRate, value);
    value.dwValue = 7;
    sm->set(id, champ_dwStartLoop, value);
    value.bValue = 61;
    sm->set(id, champ_byOriginalPitch, value);
    sm->set(id, champ_name, QString("三味線 – shamisen"));
    sm->endEditing("test");
    check(save(sf2Index, path) && readContent(path).containers == original.containers, "SFe: same containers after changing the other properties");

    // Audio
    QVector<float> data = sound->getDataFloat(false);
    for (float &sample : data)
        sample *= 0.5f;
    sm->setData(id, data);
    sm->endEditing("test");
    check(save(sf2Index, path), "SFe: save a sample that has been changed");
    Content content = readContent(path);
    check(content.types.count() == original.types.count() && content.types[0] == Sf2Reader::CONTAINER_FLAC &&
          content.containers.mid(1) == original.containers.mid(1), "SFe: changed audio in FLAC, other containers kept");
    check(getDifference(content.audio[0], data) <= 1.0f / 65536.0f + 1e-6f, "SFe: audio of the sample changed");
    const QByteArray file1 = read(path);
    check(save(sf2Index, path) && read(path) == file1, "SFe: second save identical");

    // Undo after the save: the original container is back
    sm->undo(sf2Index);
    check(sound->getContainer().type == original.types[0] && sound->readRawData() == original.containers[0] &&
          sound->getDataFloat(false) == original.audio[0], "SFe: original container after an undo");
    check(save(sf2Index, path) && readContent(path).containers == original.containers, "SFe: original containers saved after an undo");
    sm->redo(sf2Index);
    check(save(sf2Index, path) && read(path) == file1, "SFe: same file after a redo");
    close(sf2Index);

    // The samples that were not in memory are read in the new file, even if the original one does not exist anymore
    const QString copyPath = dir.filePath("copy.sfe"), newPath = dir.filePath("new.sfe");
    QFile::remove(copyPath);
    QFile::copy(sfePath, copyPath);
    sf2Index = open(copyPath);
    check(save(sf2Index, newPath), "SFe: save in another file");
    QFile::remove(copyPath);
    bool isSame = true;
    EltID idSmpl(elementSmpl, sf2Index);
    foreach (int i, sm->getSiblings(idSmpl))
    {
        idSmpl.indexElt = i;
        isSame &= sm->getSound(idSmpl)->getDataFloat(false) == original.audio[i];
    }
    check(isSame, "SFe: samples read in the new file");

    // Replace the file being read
    check(save(sf2Index, newPath) && readContent(newPath).containers == original.containers, "SFe: save in the same file");
    close(sf2Index);
}

// Conversions, with an undo giving the initial soundfont
static void testConversions(QString sf2Path, QString sf3Path, QString sfePath, QDir dir)
{
    SoundfontManager * sm = SoundfontManager::getInstance();

    // From sf2, in the two ways
    const Content original = readContent(sf2Path);
    int sf2Index = open(sf2Path);
    const QString referencePath = dir.filePath("reference.sf2"), undonePath = dir.filePath("undone.sf2");
    save(sf2Index, referencePath);
    for (bool isExtended : { false, true })
    {
        SfeConversion conversion(sm);
        conversion.convertToSfe(sf2Index, isExtended);
        sm->endEditing("test");
        sm->undo(sf2Index);
        check(sm->getFormat(sf2Index) == FORMAT_SF2 && save(sf2Index, undonePath) && read(undonePath) == read(referencePath),
              QString("sf2 to SFe, undone: same file (extended: %1)").arg(isExtended));
    }

    // All the samples are in FLAC and have the same values
    const QString sfePath2 = dir.filePath("converted.sfe");
    SfeConversion conversion(sm);
    conversion.convertToSfe(sf2Index, false);
    sm->endEditing("test");
    check(save(sf2Index, sfePath2), "sf2 to SFe: save");
    Content converted = readContent(sfePath2);
    check(converted.types.count(Sf2Reader::CONTAINER_FLAC) == original.types.count() && converted.audio == original.audio,
          "sf2 to SFe: FLAC, same values");
    conversion.convertFromSfe(sf2Index, false);
    sm->endEditing("test");
    check(save(sf2Index, undonePath) && readContent(undonePath).audio == original.audio, "SFe to sf2 in the same session: same values");
    close(sf2Index);

    // From sf3: compressed samples kept, the other ones in FLAC
    const Content compressed = readContent(sf3Path);
    sf2Index = open(sf3Path);
    EltID id(elementSmpl, sf2Index, 0);
    sm->setData(id, sm->getSound(id)->getDataFloat(false));
    sm->endEditing("test");
    conversion.convertToSfe(sf2Index, false);
    check(save(sf2Index, sfePath2), "sf3 to SFe: save");
    converted = readContent(sfePath2);
    check(converted.types.count() > 1 && converted.types[0] == Sf2Reader::CONTAINER_FLAC &&
          converted.types.count(Sf2Reader::CONTAINER_VORBIS) == compressed.containers.count() - 1 &&
          converted.containers.mid(1) == compressed.containers.mid(1), "sf3 to SFe: Ogg Vorbis kept, FLAC for the sample changed");
    close(sf2Index);

    // sf3 file with a sample changed, saved without compressing it
    sf2Index = open(sf3Path);
    id.indexSf2 = sf2Index;
    sm->setData(id, sm->getSound(id)->getDataFloat(false));
    const QString sf3Path2 = dir.filePath("edited.sf3");
    check(save(sf2Index, sf3Path2), "sf3: save a sample that has been changed, without compression");
    converted = readContent(sf3Path2);
    check(converted.audio.count() == compressed.audio.count() && converted.containers[0].isEmpty() &&
          getDifference(converted.audio[0], compressed.audio[0]) < 1e-4f &&
          converted.containers.mid(1) == compressed.containers.mid(1), "sf3: content of the file");
    close(sf2Index);

    // From SFe to sf2 and sf3
    sf2Index = open(sfePath);
    save(sf2Index, dir.filePath("reference.sfe"));
    for (bool isSf3 : { false, true })
    {
        conversion.convertFromSfe(sf2Index, isSf3);
        sm->endEditing("test");
        check(sm->getFormat(sf2Index) == (isSf3 ? FORMAT_SF3 : FORMAT_SF2) && !conversion.getLosses().isEmpty(), "SFe to sf2 or sf3: converted, with losses");
        sm->undo(sf2Index);
        check(sm->getFormat(sf2Index) == FORMAT_SFE && save(sf2Index, dir.filePath("undone.sfe")) &&
              read(dir.filePath("undone.sfe")) == read(dir.filePath("reference.sfe")), "SFe to sf2 or sf3, undone: same file");
    }
    close(sf2Index);
}

// Presets copied in a new soundfont of each format, with the default modulators of the source or the ones of the format
// (the difference being added in the instruments): they must sound as in a file converted, see tests/sfe/run_writer_tests.py
static void testCopies(QString sf2Path, QString sfePath, QDir dir)
{
    SoundfontManager * sm = SoundfontManager::getInstance();
    for (QString path : { sf2Path, sfePath })
    {
        int source = open(path);
        for (bool isSfe : { false, true })
        {
            for (bool isSameDefaults : { true, false })
            {
                EltID idDest(elementSf2);
                idDest.indexSf2 = sm->add(idDest);
                if (isSfe)
                    SfeConversion(sm).convertToSfe(idDest.indexSf2, false);
                AttributeValue value;
                value.wValue = 24;
                sm->set(idDest, champ_wBpsSave, value);
                Duplicator duplicator;
                duplicator.setNonInteractive();
                if (isSameDefaults)
                    duplicator.copyDefaultModulators(source, idDest.indexSf2);
                EltID id(elementPrst, source);
                foreach (int i, sm->getSiblings(id))
                {
                    id.indexElt = i;
                    duplicator.copy(id, idDest);
                }
                sm->endEditing("test");
                const QString name = QString("copy_%1_%2.%3").arg(QFileInfo(path).suffix()).arg(isSameDefaults ? 1 : 0).arg(isSfe ? "sfe" : "sf2");
                check(save(idDest.indexSf2, dir.filePath(name)), "copies: " + name);
                close(idDest.indexSf2);
            }
        }
        close(source);
    }
}

int main(int argc, char * argv[])
{
    QCoreApplication app(argc, argv);
    if (argc != 5)
    {
        printf("Usage: %s <working directory> <sf2 file> <sf3 file> <SFe file>\n", argv[0]);
        return 1;
    }
    QDir dir(QString::fromLocal8Bit(argv[1]));
    dir.mkpath(".");
    const QString sf2Path = QFileInfo(QString::fromLocal8Bit(argv[2])).absoluteFilePath();
    const QString sf3Path = QFileInfo(QString::fromLocal8Bit(argv[3])).absoluteFilePath();
    const QString sfePath = QFileInfo(QString::fromLocal8Bit(argv[4])).absoluteFilePath();
    InputFactory::enableSfe();

    testSfeSamples(sfePath, dir);
    testConversions(sf2Path, sf3Path, sfePath, dir);
    testCopies(sf2Path, sfePath, dir);

    printf("%d failure(s)\n", s_failures);
    SoundfontManager::kill();
    return s_failures > 0 ? 1 : 0;
}
