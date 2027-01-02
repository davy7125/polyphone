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

#ifndef MCPMODULATORS_H
#define MCPMODULATORS_H

#include <QJsonObject>
#include <QJsonArray>
#include "basetypes.h"

// Modulators of the instruments, presets, divisions and soundfonts (default modulators) in a readable form for the AI
class McpModulators
{
public:
    // Modulators of an instrument, preset (global), division or soundfont (own default modulators)
    static QJsonArray getAll(EltID idParent);

    // Description of a modulator
    static QJsonObject toJson(EltID idMod);
    static QJsonObject toJson(const ModulatorData &modulator); // Without identifier

    // Default modulators applied in a soundfont: its own list (with the identifiers "sfN/modM") or the one of the
    // sf2 specification
    static QJsonObject getDefaults(int indexSf2);

    // Own list of default modulators or not. With an own list, the modulators given replace the current ones (if
    // there was no own list, it starts with the default modulators of the specification)
    static void setDefaults(int indexSf2, bool ownList, const QJsonArray * modulators);

    // Add a modulator to an instrument, preset, division or soundfont (own default modulators), return its identifier
    static EltID add(EltID idParent, QJsonObject description);

    // Change the specified fields of a modulator
    static void update(EltID idMod, QJsonObject description);

    // Text describing the fields of a modulator (for the function descriptions)
    static const char * FORMAT;

private:
    static EltID getModId(EltID idParent, int indexMod);
    static QJsonValue sourceToJson(SFModulator source, quint32 curve);
    static SFModulator readSource(QJsonValue value, QString fieldName);
    static QString nativeUnit(AttributeType champ);

    // Curve of a source (SFe), that must be allowed in the soundfont
    static void updateCurve(EltID idMod, SFModulator source, QJsonValue description, QString fieldName);

    // Links between modulators, kept consistent as in the modulator editor
    static bool isLink(SFModulator source);
    static QList<EltID> getInputs(EltID idMod); // Modulators linked to a modulator
    static void removeInputs(EltID idMod); // The modulators linked to a modulator no longer feed it
    static void updateLinkSource(EltID idMod, quint16 destination); // Source of a target: "link" if it has inputs
};

#endif // MCPMODULATORS_H
