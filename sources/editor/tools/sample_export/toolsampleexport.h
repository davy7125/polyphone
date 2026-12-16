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

#ifndef TOOLSAMPLEEXPORT_H
#define TOOLSAMPLEEXPORT_H

#include "abstracttooliterating.h"
#include <QObject>
#include <QMutex>

class ToolSampleExport: public AbstractToolIterating
{
    Q_OBJECT

public:
    ToolSampleExport() : AbstractToolIterating(elementSmpl)
    {
        _openWaitDialogJustInProcess = true;
    }

    /// Icon, label and category displayed to the user to describe the tool
    QString getIconName() const override
    {
        return ":/tool/file-audio.svg";
    }

    QString getCategory() const override
    {
        return tr("Files");
    }

    /// Internal identification
    QString getToolName() const override
    {
        return "wavExport";
    }

    /// Destination directory, used instead of asking it (automation) if not empty
    void setDirectory(QString directory) { _forcedDirectory = directory; }

    /// Method executed before the iterating process
    void beforeProcess(IdList ids) override;

    /// Process an element
    void process(SoundfontManager * sm, EltID id, AbstractToolParameters * parameters) override;

protected:
    QString getLabelInternal() const override
    {
        return tr("Wav export") + "...";
    }

    /// Get the warning to display after the tool is run
    QString getWarning() override;

private:
    QString getFilePath(SoundfontManager *sm, EltID id1, EltID id2, bool isStereo);

    QMutex _mutex;
    IdList _exportedSamples;
    QString _dirPath;
    QString _forcedDirectory;
    QString _error; // First file that could not be written
};

#endif // TOOLSAMPLEEXPORT_H
