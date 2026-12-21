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


#include "tablecornerwidget.h"
#include <QPushButton>
#include <QHBoxLayout>
#include "contextmanager.h"

TableCornerWidget::TableCornerWidget(QWidget * parent) : QWidget(parent)
{
    _pushAll = new QPushButton(tr("All"), this);
    _pushAll->setObjectName("tableRowsAll");
    _pushAll->setToolTip(tr("Display all parameters"));
    _pushUsed = new QPushButton(tr("Used"), this);
    _pushUsed->setObjectName("tableRowsUsed");
    _pushUsed->setToolTip(tr("Display only the parameters having a value"));
    _pushAdd = new QPushButton(this);
    _pushAdd->setObjectName("tableRowsAdd");
    _pushAdd->setToolTip(tr("Display another parameter"));
    _pushAdd->setIcon(ContextManager::theme()->getColoredSvg(":/icons/plus.svg", QSize(10, 10), ThemeManager::BUTTON_TEXT));
    _pushAdd->setIconSize(QSize(10, 10));

    foreach (QPushButton * button, QList<QPushButton *>() << _pushAll << _pushUsed << _pushAdd)
    {
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
    }
    _pushAll->setCheckable(true);
    _pushUsed->setCheckable(true);
    _pushAll->setChecked(true);

    QHBoxLayout * layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);
    layout->addStretch();
    layout->addWidget(_pushAll);
    layout->addWidget(_pushUsed);
    layout->addSpacing(4);
    layout->addWidget(_pushAdd);
    layout->addStretch();

    // Style: segmented control, same background as the corner of the table
    QString border = ContextManager::theme()->getColor(ThemeManager::BORDER).name();
    QString buttonText = ContextManager::theme()->getColor(ThemeManager::BUTTON_TEXT).name();
    QString hovered = ThemeManager::mix(ContextManager::theme()->getColor(ThemeManager::BUTTON_BACKGROUND),
                                        ContextManager::theme()->getColor(ThemeManager::BUTTON_TEXT), 0.12).name();
    QString disabled = ContextManager::theme()->getColor(ThemeManager::BUTTON_TEXT, ThemeManager::DISABLED).name();
    QString highlighted = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND).name();
    QString highlightedText = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT).name();
    this->setAttribute(Qt::WA_StyledBackground, true);
    this->setStyleSheet(
        "TableCornerWidget{background:" + ContextManager::theme()->getColor(ThemeManager::BUTTON_BACKGROUND).name() +
        ";border:1px solid " + border + ";border-top:0;border-left:0}"
        "QPushButton{background:transparent;color:" + buttonText + ";border:1px solid " + border + ";padding:1px 6px}"
        "QPushButton:hover{background:" + hovered + "}"
        "QPushButton:checked{background:" + highlighted + ";color:" + highlightedText + "}"
        "QPushButton:disabled{color:" + disabled + "}"
        "QPushButton#tableRowsAll{border-top-left-radius:3px;border-bottom-left-radius:3px}"
        "QPushButton#tableRowsUsed{border-left:0;border-top-right-radius:3px;border-bottom-right-radius:3px}"
        "QPushButton#tableRowsAdd{border-radius:3px;padding:1px 4px}");

    // Same height for the button "+" (an icon) and the buttons with a text
    _pushAdd->setFixedHeight(_pushAll->sizeHint().height());

    connect(_pushAll, SIGNAL(clicked()), this, SLOT(onModeClicked()));
    connect(_pushUsed, SIGNAL(clicked()), this, SLOT(onModeClicked()));
    connect(_pushAdd, SIGNAL(clicked()), this, SIGNAL(addClicked()));
}

void TableCornerWidget::setUsedRowsOnly(bool usedRowsOnly)
{
    _pushAll->setChecked(!usedRowsOnly);
    _pushUsed->setChecked(usedRowsOnly);
}

void TableCornerWidget::setAddEnabled(bool isEnabled)
{
    _pushAdd->setEnabled(isEnabled);
}

QPoint TableCornerWidget::getAddMenuPosition()
{
    return _pushAdd->mapToGlobal(QPoint(0, _pushAdd->height()));
}

void TableCornerWidget::onModeClicked()
{
    // A checked button cannot be unchecked by a click
    bool usedRowsOnly = (sender() == _pushUsed);
    this->setUsedRowsOnly(usedRowsOnly);
    emit usedRowsOnlyChanged(usedRowsOnly);
}
