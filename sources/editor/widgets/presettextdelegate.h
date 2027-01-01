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

#ifndef PRESETTEXTDELEGATE_H
#define PRESETTEXTDELEGATE_H

#include <QStyledItemDelegate>

// Texts containing the number of a preset or of a bank, for instance "000.066:005 Name": the bank LSB after the dot, if
// any, is drawn as a small bold superscript without the dot. The text must be the one of a preset or of a bank (the name
// of another element could look like a bank). The other texts are drawn as usual.
class PresetTextDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit PresetTextDelegate(QObject * parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter * painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    // Same as QStyledItemDelegate::paint, with an option already initialized
    static void paintItem(QPainter * painter, QStyleOptionViewItem option);

    // True if a bank LSB is in the text, which is split into what precedes the LSB (without the dot), the LSB and the end
    static bool splitText(const QString &text, QString &before, QString &lsb, QString &after);

    // Draw a text with the font and the pen of the painter, elided if the place is missing (line by line)
    static void drawText(QPainter * painter, const QRect &rect, Qt::Alignment alignment, const QString &text,
                         Qt::TextElideMode elideMode);

private:
    static void drawLine(QPainter * painter, const QRect &rect, Qt::Alignment alignment, const QString &text,
                         Qt::TextElideMode elideMode);
};

#endif // PRESETTEXTDELEGATE_H
