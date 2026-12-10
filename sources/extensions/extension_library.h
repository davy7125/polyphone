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
**             Date: 01.01.2013                                           **
***************************************************************************/

#ifndef EXTENSION_LIBRARY_H
#define EXTENSION_LIBRARY_H

#include <QtPlugin>
class ExtensionManagerMidi;
class ExtensionManagerView;

/// Interface of the root object of an extension library, a Qt plugin loaded by ExtensionManager. The library uses the
/// classes of Polyphone, whose executable exports its symbols: it is built with polyphone_add_extension() (CMake, see
/// cmake/extensions.cmake) for one version of Polyphone, written in its metadata and checked before it is loaded.
///
/// Root object of a library:
///
///     class MyExtensionLibrary: public QObject, public ExtensionLibrary
///     {
///         Q_OBJECT
///         Q_PLUGIN_METADATA(IID ExtensionLibrary_iid FILE "polyphone_extension.json")
///         Q_INTERFACES(ExtensionLibrary)
///
///     public:
///         void initialize(ExtensionManagerMidi * midi, ExtensionManagerView * view) override
///         {
///             midi->store(new MyMidiExtension());
///         }
///     };
class ExtensionLibrary
{
public:
    virtual ~ExtensionLibrary() {}

    /// Called once, when the library is loaded: the extensions are created and stored in the managers, which delete
    /// them when Polyphone closes (the library is never unloaded)
    virtual void initialize(ExtensionManagerMidi * midi, ExtensionManagerView * view) = 0;
};

#define ExtensionLibrary_iid "io.polyphone.ExtensionLibrary"
Q_DECLARE_INTERFACE(ExtensionLibrary, ExtensionLibrary_iid)

#endif // EXTENSION_LIBRARY_H
