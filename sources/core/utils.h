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

#ifndef UTILS_H
#define UTILS_H

#include <QString>
class QMimeData;

class Utils
{
public:
    static void prepareStaticVariables();

    /// Natural comparison of two strings: -1 if a is before b, 0 if they are identical, 1 if a is after b
    /// Unicode Collation Algorithm with the root order of CLDR and its "numeric" option (as ICU):
    ///  1. whitespaces < punctuation < symbols < currency signs < numbers < letters, sequences of digits being compared
    ///     by their value ("2" < "10") and letters without their accent and case ("Piano" = "piano" = "píano"),
    ///  2. then accents ("piano" < "píano"),
    ///  3. then case, uppercase first ("Piano" < "piano"),
    ///  4. then leading zeros, more zeros first ("01" < "1"),
    ///  5. then code points, so that only identical strings are equal.
    static int naturalOrder(const QString &a, const QString &b);

    /// Remove all accents
    /// Can be useful for sorting strings
    static QString removeAccents(QString s);

    /// Replace consecutive spaces (or any other whitespace) by a single space
    /// Useful for searching a text whatever the number of spaces
    static QString simplifySpaces(QString s);

    /// Return the first letters in common from a list of string
    static QString commonPart(QStringList list);

    /// Encrypt / decrypt data
    static QString rsaEncrypt(QString input);

    /// Conversion functions
    static qint8 round8(double value);
    static qint16 round16(double value);
    static qint32 round32(double value);
    static double roundSignificant(double value, int significantDigits = 4); // 0 if value is not finite
    static qint32 floatToInt24(float f);
    static float int24ToFloat(qint32 i);

    static QString fixFilePath(QString filePath);
    static QString removeForbiddenFilePathCharacters(QString str);

    // Text of a bank number (champ_wBank): "003", or "000.066" (MSB and LSB: MIDI controllers 0 and 32) if it has an LSB,
    // in the upper byte, or if the LSB is required. The numbers are padded with zeros until the width, which is at least
    // 3 with an LSB so that the text is not read as a decimal number.
    static QString bankToString(int bank, int width = 3, bool withLsb = false);

    // Number for sorting the banks by MSB then LSB: both bytes of champ_wBank are swapped (also the way back)
    static quint16 bankOrder(quint16 bank) { return static_cast<quint16>(bank << 8 | bank >> 8); }

    // Local files and directories of a drag & drop, written like the paths given by the file dialogs
    static QStringList getDroppedPaths(const QMimeData * mimeData);

    static bool isValidUtf8(QByteArray data); // Read by QString::fromUtf8 without replacing anything
    static QString getFormattedSize(qint64 bytes);

private:
    static QString removeSuffix(QString txt);

    static QString s_diacriticLetters;
    static QStringList s_noDiacriticLetters;
    static float s_floatConversionCoef;
};

#endif // UTILS_H
