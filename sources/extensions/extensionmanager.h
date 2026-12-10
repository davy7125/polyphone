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

#ifndef EXTENSIONMANAGER_H
#define EXTENSIONMANAGER_H

#include "extensionmanager_midi.h"
#include "extensionmanager_view.h"
#include <QStringList>
class QPluginLoader;

/// Extensions loaded when first used: libraries named polyphone_extension_* (extension_library.h), each one built for
/// this version of Polyphone. Searched in the folder of the executable, then in the folders of the system (see
/// getDirectories()), a library found in several folders being loaded once.
class ExtensionManager
{
public:
    // Link to the MIDI controllers
    static ExtensionManagerMidi * midi();
    
    // Link to the views
    static ExtensionManagerView * view();

    // FINALLY, kill everything that has been built
    static void kill();

private:
    ExtensionManager();
    ~ExtensionManager();
    static ExtensionManager * instance();
    void loadLibraries();
    bool loadLibrary(QString path);
    static QStringList getDirectories();
    static ExtensionManager * s_instance;

    ExtensionManagerMidi * _midi;
    ExtensionManagerView * _view;
    QList<QPluginLoader *> _loaders;
};

#endif // EXTENSIONMANAGER_H
