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

#include "sf2pdtapart.h"
#include "sf2sdtapart.h"
#include <QDataStream>
#include <algorithm>
#include "sound.h"

Sf2PdtaPart::Sf2PdtaPart() :
    _isValid(false),
    _pdtaSize(0)
{

}

quint32 Sf2PdtaPart::prepareBeforeWritingData(Sf2SdtaPart* sdtaPart, bool isSf3)
{
    // Constant strings
    memcpy(_LIST, "LIST", 4);
    memcpy(_pdta, "pdta", 4);
    memcpy(_phdr, "phdr", 4);
    memcpy(_pbag, "pbag", 4);
    memcpy(_pmod, "pmod", 4);
    memcpy(_pgen, "pgen", 4);
    memcpy(_inst, "inst", 4);
    memcpy(_ibag, "ibag", 4);
    memcpy(_imod, "imod", 4);
    memcpy(_igen, "igen", 4);
    memcpy(_shdr, "shdr", 4);

    // Sample properties
    quint32 position = 0;
    for (int i = 0; i < sdtaPart->_sounds.count(); i++)
    {
        Sound* sound = sdtaPart->_sounds[i];

        // The addresses of a sample in a ROM are kept, no data being in the file. The type may have lost or kept the bit
        // "ROM" after an edition: it depends on the data
        if (sound->isRom())
        {
            quint32 romStart = sound->getRomStart();
            _shdrs[i]._start.value = romStart;
            _shdrs[i]._end.value = romStart + sound->getRomLength();
            _shdrs[i]._startLoop.value = romStart + sound->getUInt32(champ_dwStartLoop);
            _shdrs[i]._endLoop.value = romStart + sound->getUInt32(champ_dwEndLoop);
            _shdrs[i]._sfSampleType.value |= 0x8000;
            continue;
        }
        _shdrs[i]._sfSampleType.value &= 0x7FFF;

        char* rawData = nullptr;
        quint32 rawDataLength = 0;
        if (isSf3 && sound->isVorbis())
            sound->getRawData(rawData, rawDataLength);

        _shdrs[i]._start.value = position;
        if (isSf3)
            _shdrs[i]._end.value = position + (rawDataLength > 0 ? rawDataLength : 2 * sound->getUInt32(champ_dwLength));
        else
            _shdrs[i]._end.value = position + sound->getUInt32(champ_dwLength);
        _shdrs[i]._startLoop.value = (isSf3 ? 0 : position) + sound->getUInt32(champ_dwStartLoop);
        _shdrs[i]._endLoop.value = (isSf3 ? 0 : position) + sound->getUInt32(champ_dwEndLoop);
        _shdrs[i]._sfSampleType.value |= (rawDataLength > 0 ? 0x10 : 0x00);

        // Go on
        position = _shdrs[i]._end.value;
        if (rawDataLength > 0)
        {
            // Possible padding
            if (rawDataLength % 4 != 0)
                position += 4 - (rawDataLength % 4);
        }
        else
        {
            // 46 zeros for non-compressed samples
            position += isSf3 ?  2 * 46 : 46;
        }
    }

    // Sizes
    _phdrSize.value = 38 * _phdrs.count();
    _pbagSize.value = 4 * _pbags.count();
    _pmodSize.value = 10 * _pmods.count();
    _pgenSize.value = 4 * _pgens.count();
    _instSize.value = 22 * _insts.count();
    _ibagSize.value = 4 * _ibags.count();
    _imodSize.value = 10 * _imods.count();
    _igenSize.value = 4 * _igens.count();
    _shdrSize.value = 46 * _shdrs.count();

    // Total size
    _pdtaSize = _phdrSize.value + _pbagSize.value + _pmodSize.value +
                _pgenSize.value + _instSize.value + _ibagSize.value +
                _imodSize.value +  _igenSize.value + _shdrSize.value +
                8 * 9 + 4;
    return 8 + _pdtaSize.value;
}

QByteArray Sf2PdtaPart::encode(QString text, int maxSize)
{
    QByteArray data = text.toLatin1();
    if (QString::fromLatin1(data) == text)
        return data.left(maxSize);
    for (data = text.toUtf8(); data.size() > maxSize; data = text.toUtf8())
        text.chop(text.size() > 1 && text.at(text.size() - 1).isLowSurrogate() ? 2 : 1);
    return data;
}

bool Sf2PdtaPart::hasLongName() const
{
    auto isLong = [](const auto &header) { return header._name.size() > 20; };
    return std::any_of(_phdrs.begin(), _phdrs.end(), isLong) || std::any_of(_insts.begin(), _insts.end(), isLong) ||
           std::any_of(_shdrs.begin(), _shdrs.end(), isLong);
}

QByteArray Sf2PdtaPart::getXdta() const
{
    QByteArray xdta("xdta");
    auto addUInt16 = [&xdta](quint32 value) {
        xdta.append(static_cast<char>(value & 0xFF));
        xdta.append(static_cast<char>((value >> 8) & 0xFF));
    };
    auto addHeader = [&xdta, &addUInt16](const char * name, int size) {
        xdta.append(name, 4);
        addUInt16(static_cast<quint32>(size) & 0xFFFF);
        addUInt16(static_cast<quint32>(size) >> 16);
    };
    auto addZeros = [&xdta](int size) { xdta.append(QByteArray(size, '\0')); };
    auto addName = [&xdta, &addZeros](const QByteArray &name) {
        const QByteArray end = name.mid(20, 20);
        xdta.append(end);
        addZeros(20 - static_cast<int>(end.size()));
    };
    auto addBags = [&](const char * name, const QVector<Sf2PdtaPart_bag> &bags) {
        addHeader(name, 4 * bags.count());
        for (const Sf2PdtaPart_bag &bag : bags)
        {
            addUInt16(bag._genIndex >> 16);
            addUInt16(bag._modIndex >> 16);
        }
    };

    addHeader("phdr", 38 * _phdrs.count());
    for (const Sf2PdtaPart_phdr &phdr : _phdrs)
    {
        addName(phdr._name);
        addZeros(4); // Preset and bank
        addUInt16(phdr._pBagIndex >> 16);
        addZeros(12);
    }
    addBags("pbag", _pbags);
    addHeader("pmod", 10); // Terminal records only
    addZeros(10);
    addHeader("pgen", 4);
    addZeros(4);

    addHeader("inst", 22 * _insts.count());
    for (const Sf2PdtaPart_inst &inst : _insts)
    {
        addName(inst._name);
        addUInt16(inst._iBagIndex >> 16);
    }
    addBags("ibag", _ibags);
    addHeader("imod", 10);
    addZeros(10);
    addHeader("igen", 4);
    addZeros(4);

    addHeader("shdr", 46 * _shdrs.count()); // The index of the linked sample always has 16 bits
    for (const Sf2PdtaPart_shdr &shdr : _shdrs)
    {
        addName(shdr._name);
        addZeros(26);
    }
    return xdta;
}

QDataStream & operator << (QDataStream &out, Sf2PdtaPart &pdta)
{
    // "LIST"
    if (out.writeRawData(pdta._LIST, 4) != 4)
        return out;

    // Size of the section "pdta"
    out << pdta._pdtaSize;

    // "pdta"
    if (out.writeRawData(pdta._pdta, 4) != 4)
        return out;

    /// Write PHDR

    // "phdr"
    if (out.writeRawData(pdta._phdr, 4) != 4)
        return out;

    // Size of the section "phdr"
    out << pdta._phdrSize;

    for (int i = 0; i < pdta._phdrs.count(); i++)
        out << pdta._phdrs[i];

    /// Write PBAG

    // "pbag"
    if (out.writeRawData(pdta._pbag, 4) != 4)
        return out;

    // Size of the section "pbag"
    out << pdta._pbagSize;

    for (int i = 0; i < pdta._pbags.count(); i++)
        out << pdta._pbags[i];

    /// Write PMOD

    // "pmod"
    if (out.writeRawData(pdta._pmod, 4) != 4)
        return out;

    // Size of the section "pmod"
    out << pdta._pmodSize;

    for (int i = 0; i < pdta._pmods.count(); i++)
        out << pdta._pmods[i];

    /// Write PGEN

    // "pgen"
    if (out.writeRawData(pdta._pgen, 4) != 4)
        return out;

    // Size of the section "pgen"
    out << pdta._pgenSize;

    for (int i = 0; i < pdta._pgens.count(); i++)
        out << pdta._pgens[i];

    /// Write INST

    // "inst"
    if (out.writeRawData(pdta._inst, 4) != 4)
        return out;

    // Size of the section "inst"
    out << pdta._instSize;

    for (int i = 0; i < pdta._insts.count(); i++)
        out << pdta._insts[i];

    /// Write IBAG

    // "ibag"
    if (out.writeRawData(pdta._ibag, 4) != 4)
        return out;

    // Size of the section "ibag"
    out << pdta._ibagSize;

    for (int i = 0; i < pdta._ibags.count(); i++)
        out << pdta._ibags[i];

    /// Write IMOD

    // "imod"
    if (out.writeRawData(pdta._imod, 4) != 4)
        return out;

    // Size of the section "imod"
    out << pdta._imodSize;

    for (int i = 0; i < pdta._imods.count(); i++)
        out << pdta._imods[i];

    /// Write IGEN

    // "igen"
    if (out.writeRawData(pdta._igen, 4) != 4)
        return out;

    // Size of the section "igen"
    out << pdta._igenSize;

    for (int i = 0; i < pdta._igens.count(); i++)
        out << pdta._igens[i];

    /// Write SHDR

    // "shdr"
    if (out.writeRawData(pdta._shdr, 4) != 4)
        return out;

    // Size of the section "shdr"
    out << pdta._shdrSize;

    for (int i = 0; i < pdta._shdrs.count(); i++)
        out << pdta._shdrs[i];

    pdta._isValid = true;
    return out;
}
