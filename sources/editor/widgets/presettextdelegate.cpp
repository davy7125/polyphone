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

#include "presettextdelegate.h"
#include <QApplication>
#include <QPainter>
#include <QRegularExpression>

void PresetTextDelegate::paint(QPainter * painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    paintItem(painter, opt);
}

void PresetTextDelegate::paintItem(QPainter * painter, QStyleOptionViewItem option)
{
    const QWidget * widget = option.widget;
    QStyle * style = (widget == nullptr) ? QApplication::style() : widget->style();
    QString before, lsb, after;
    if (!splitText(option.text, before, lsb, after))
    {
        style->drawControl(QStyle::CE_ItemViewItem, &option, painter, widget);
        return;
    }

    // Everything except the text (background, check box, icon, focus), then the text with the same margin as the style
    QString text = option.text;
    QRect rect = style->subElementRect(QStyle::SE_ItemViewItemText, &option, widget);
    int margin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, &option, widget) + 1;
    option.text = "";
    style->drawControl(QStyle::CE_ItemViewItem, &option, painter, widget);

    QPalette::ColorGroup group = !(option.state & QStyle::State_Enabled) ? QPalette::Disabled :
                                     ((option.state & QStyle::State_Active) ? QPalette::Normal : QPalette::Inactive);
    painter->save();
    painter->setClipRect(option.rect, Qt::IntersectClip);
    painter->setFont(option.font);
    painter->setPen(option.palette.color(group, (option.state & QStyle::State_Selected) ? QPalette::HighlightedText :
                                                                                         QPalette::Text));
    drawText(painter, rect.adjusted(margin, 0, -margin, 0),
             QStyle::visualAlignment(option.direction, option.displayAlignment), text, option.textElideMode);
    painter->restore();
}

bool PresetTextDelegate::splitText(const QString &text, QString &before, QString &lsb, QString &after)
{
    // No digit before the bank, so that the name of a preset is never concerned
    static const QRegularExpression regex("^([^0-9]*[0-9]{3})\\.([0-9]{3})(?![0-9])(.*)$",
                                          QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatch match = regex.match(text);
    if (!match.hasMatch())
        return false;
    before = match.captured(1);
    lsb = match.captured(2);
    after = match.captured(3);
    return true;
}

void PresetTextDelegate::drawText(QPainter * painter, const QRect &rect, Qt::Alignment alignment, const QString &text,
                                  Qt::TextElideMode elideMode)
{
    // The delegates replace the line breaks by line separators
    QStringList lines = QString(text).replace(QChar(QChar::LineSeparator), QChar('\n')).split('\n');
    QFontMetrics metrics(painter->font());
    int height = metrics.height() + (lines.count() - 1) * metrics.lineSpacing();
    int top = rect.top();
    if (alignment & Qt::AlignBottom)
        top = rect.bottom() + 1 - height;
    else if (!(alignment & Qt::AlignTop))
        top += rect.height() / 2 - height / 2; // Same rounding as the style
    for (int i = 0; i < lines.count(); i++)
        drawLine(painter, QRect(rect.left(), top + i * metrics.lineSpacing(), rect.width(), metrics.height()), alignment,
                 lines[i], elideMode);
}

void PresetTextDelegate::drawLine(QPainter * painter, const QRect &rect, Qt::Alignment alignment, const QString &text,
                                  Qt::TextElideMode elideMode)
{
    QFont font = painter->font();
    QFontMetrics metrics(font);
    QString before, lsb, after;
    bool hasLsb = splitText(text, before, lsb, after);
    if (!hasLsb)
        before = metrics.elidedText(text, elideMode, rect.width());

    // The font of the LSB is different enough for not drawing the dot
    QFont smallFont = font;
    if (font.pointSizeF() > 0)
        smallFont.setPointSizeF(font.pointSizeF() * 0.65);
    else
        smallFont.setPixelSize(qMax(1, qRound(font.pixelSize() * 0.65)));
    smallFont.setBold(true);
    QFontMetrics smallMetrics(smallFont);

    // Only the end is elided, the numbers being always visible
    int beforeWidth = metrics.horizontalAdvance(before);
    int lsbWidth = hasLsb ? smallMetrics.horizontalAdvance(lsb) + 2 : 0;
    if (hasLsb)
        after = metrics.elidedText(after, elideMode, qMax(0, rect.width() - beforeWidth - lsbWidth));

    int x = rect.left();
    int width = beforeWidth + lsbWidth + metrics.horizontalAdvance(after);
    if (alignment & Qt::AlignHCenter)
        x += qMax(0, rect.width() / 2 - width / 2);
    else if (alignment & Qt::AlignRight)
        x += qMax(0, rect.width() - width);
    int y = rect.top() + metrics.ascent();

    painter->drawText(x, y, before);
    if (!hasLsb)
        return;

    // The top of the small digits is aligned with the top of the others
    painter->setFont(smallFont);
    painter->drawText(x + beforeWidth + 1, y - metrics.capHeight() + smallMetrics.capHeight(), lsb);
    painter->setFont(font);
    painter->drawText(x + beforeWidth + lsbWidth, y, after);
}
