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

#include "soundfontfilter.h"
#include "repositorymanager.h"
#include <QRegularExpression>

SoundfontFilter::SoundfontFilter() :
    _searchText(""),
    _catId(-1),
    _licenseFlags(SoundfontInformation::LicenseFlag::NONE),
    _maxSize(-1)
{

}

void SoundfontFilter::setSearchText(QString text)
{
    _searchText = text;
    _searchAuthor.clear();

    // Author specified?
    static const QRegularExpression regExp("Author:\"([^\"]*)\"");
    QRegularExpressionMatch match = regExp.match(text);
    QStringList capturedText = match.capturedTexts();
    if (capturedText.count() == 2 && !capturedText[1].isEmpty())
    {
        _searchAuthor = capturedText[1];

        // Remove the author part
        text = text.replace(regExp, "").trimmed();
    }

    // Words of the remaining part
    static const QRegularExpression separator("\\s+");
    _searchWords = text.split(separator, Qt::SkipEmptyParts);
}

bool SoundfontFilter::match(SoundfontInformation * soundfontInformation)
{
    // Search text: author, then each word in the title, the category, the properties and the tags
    if (!_searchAuthor.isEmpty() && soundfontInformation->getAuthor() != _searchAuthor)
        return false;
    foreach (QString word, _searchWords)
        if (!containsText(soundfontInformation, word))
            return false;

    // Category
    if (_catId != -1 && soundfontInformation->getCategoryId() != _catId)
        return false;

    // License
    if ((int)_licenseFlags != (int)SoundfontInformation::LicenseFlag::NONE)
        if ((soundfontInformation->getLicenseFlag() & _licenseFlags) != _licenseFlags)
            return false;

    // Properties
    QMap<SoundfontInformation::Property, QStringList> properties = soundfontInformation->getProperties();
    if (!_properties[SoundfontInformation::Property::SAMPLE_SOURCE].isEmpty() &&
            !isMatching(_properties[SoundfontInformation::Property::SAMPLE_SOURCE],
                        properties[SoundfontInformation::Property::SAMPLE_SOURCE]))
        return false;
    if (!_properties[SoundfontInformation::Property::GENRE].isEmpty() &&
            !isMatching(_properties[SoundfontInformation::Property::GENRE],
                        properties[SoundfontInformation::Property::GENRE]))
        return false;
    if (!_properties[SoundfontInformation::Property::MIDI_STANDARD].isEmpty() &&
            !isMatching(_properties[SoundfontInformation::Property::MIDI_STANDARD],
                        properties[SoundfontInformation::Property::MIDI_STANDARD]))
        return false;

    // Tags
    if (!_tags.empty() && !isMatching(_tags, soundfontInformation->getTags()))
        return false;

    // Size (an unknown size doesn't match a limit)
    if (_maxSize != -1 && (soundfontInformation->getSize() <= 0 || soundfontInformation->getSize() >= _maxSize))
        return false;

    return true;
}

bool SoundfontFilter::isMatching(QStringList valuesToFind, QStringList values)
{
    foreach (QString valueToFind, valuesToFind)
    {
        if (values.contains(valueToFind))
            return true;
    }
    return false;
}

bool SoundfontFilter::containsText(SoundfontInformation * soundfontInformation, QString text)
{
    // Title
    if (soundfontInformation->getTitle().contains(text, Qt::CaseInsensitive))
        return true;

    // Category, as displayed
    if (soundfontInformation->getCategoryId() != -1 &&
            RepositoryManager::getInstance()->getCategoryName(soundfontInformation->getCategoryId()).contains(text, Qt::CaseInsensitive))
        return true;

    // Sample source, genre and MIDI standard (the license is not included)
    foreach (QStringList values, soundfontInformation->getProperties())
        foreach (QString value, values)
            if (value.contains(text, Qt::CaseInsensitive))
                return true;

    // Tags
    foreach (QString tag, soundfontInformation->getTags())
        if (tag.contains(text, Qt::CaseInsensitive))
            return true;

    return false;
}
