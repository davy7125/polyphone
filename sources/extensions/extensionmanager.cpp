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

#include "extensionmanager.h"
#include "extension_library.h"
#include <QCoreApplication>
#include <QDir>
#include <QJsonObject>
#include <QPluginLoader>

ExtensionManager * ExtensionManager::s_instance = nullptr;

ExtensionManagerMidi * ExtensionManager::midi()
{
    return instance()->_midi;
}

ExtensionManagerView * ExtensionManager::view()
{
    return instance()->_view;
}

ExtensionManager * ExtensionManager::instance()
{
    if (s_instance == nullptr)
    {
        // Libraries loaded once the instance is known: an extension may call midi() or view() when it is created
        s_instance = new ExtensionManager();
        s_instance->loadLibraries();
    }
    return s_instance;
}

void ExtensionManager::kill()
{
    delete s_instance;
    s_instance = nullptr;
}

ExtensionManager::ExtensionManager() :
    _midi(new ExtensionManagerMidi()),
    _view(new ExtensionManagerView())
{
}

ExtensionManager::~ExtensionManager()
{
    // The libraries stay loaded (deleting a QPluginLoader doesn't unload it): the code of the extensions deleted here,
    // and of the pages they created, is still there
    delete _midi;
    delete _view;
    qDeleteAll(_loaders);
}

QStringList ExtensionManager::getDirectories()
{
    QStringList directories;

    // Folder of the executable: next to polyphone.exe on Windows, the build folder otherwise
    directories << QCoreApplication::applicationDirPath();

#if defined(Q_OS_MACOS)
    // Outside the application bundle, whose signature would be broken
    directories << QDir::homePath() + "/Library/Application Support/Polyphone/extensions"
                << "/Library/Application Support/Polyphone/extensions";
#elif defined(POLYPHONE_EXTENSION_DIR)
    // Folder of the packages (.deb, .rpm): <libdir>/polyphone/extensions, given by CMake
    directories << POLYPHONE_EXTENSION_DIR;
#endif

    return directories;
}

void ExtensionManager::loadLibraries()
{
    // A library found in several folders is loaded once, from the first folder where it can be loaded
    QStringList loadedNames;
    foreach (QString directory, getDirectories())
    {
        QFileInfoList files = QDir(directory).entryInfoList(QStringList("polyphone_extension_*"), QDir::Files, QDir::Name);
        foreach (QFileInfo file, files)
        {
            if (!QLibrary::isLibrary(file.fileName()) || loadedNames.contains(file.completeBaseName()))
                continue;
            if (loadLibrary(file.absoluteFilePath()))
                loadedNames << file.completeBaseName();
        }
    }
}

bool ExtensionManager::loadLibrary(QString path)
{
    // Metadata read without loading the library: the version of Polyphone it is built for must be this one, the
    // classes of Polyphone it uses changing from one version to another
    QPluginLoader * loader = new QPluginLoader(path);
    QJsonObject metaData = loader->metaData();
    QString version = QString(SOFT_VERSION) + (QString(IDENTIFIER).isEmpty() ? "" : QString("-") + IDENTIFIER);
    QString builtFor = metaData.value("MetaData").toObject().value("polyphone").toString();

    QString error;
    if (metaData.value("IID").toString() != ExtensionLibrary_iid)
        error = "not an extension library";
    else if (builtFor != version)
        error = "built for Polyphone " + (builtFor.isEmpty() ? "?" : builtFor) + ", not " + version;
    else
    {
        // All symbols resolved when loading: a symbol missing in Polyphone stops here instead of crashing later
        loader->setLoadHints(QLibrary::ResolveAllSymbolsHint);
        ExtensionLibrary * library = qobject_cast<ExtensionLibrary *>(loader->instance());
        if (library != nullptr)
        {
            library->initialize(_midi, _view);
            _loaders << loader;
            return true;
        }

        error = loader->errorString();
        if (loader->isLoaded())
            loader->unload();
    }

    qWarning() << "Extension not loaded:" << QDir::toNativeSeparators(path) << "-" << error;
    delete loader;
    return false;
}
