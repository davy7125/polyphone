/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2024 Davy Triponney                                **
**                2014      Andrea Celani                                 **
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

#include "tablewidget.h"
#include "tabledelegate.h"
#include "contextmanager.h"
#include <QApplication>
#include <QKeyEvent>
#include <QClipboard>
#include <QPainter>
#include <QHeaderView>
#include <QScrollBar>
#include "tableheaderview.h"
#include "tableheaderviewv.h"
#include "scrollbarcornerfiller.h"
#include "attribute.h"
#include "tablecornerwidget.h"
#include <QMenu>

TableWidget::TableWidget(QWidget *parent) : QTableWidget(parent),
    _cornerWidget(nullptr),
    _usedRowsOnly(false),
    _multiGlobal(false)
{
    _unknownRow = describeRow(champ_unknown, TableRow::GROUP_GENERAL, false, false);

    _tableDelegate = new TableDelegate(this);
    setItemDelegate(_tableDelegate);
    setHorizontalHeader(new TableHeaderView(this));
    setVerticalHeader(new TableHeaderViewV(this));

    _timer = new QTimer(this);
    connect(_timer, SIGNAL(timeout()), this, SLOT(updateColors()));
    connect(this->horizontalHeader(), SIGNAL(sectionDoubleClicked(int)), this, SLOT(onSectionDoubleClicked(int)));
    connect(this, SIGNAL(itemSelectionChanged()), this, SLOT(onItemSelectionChanged()));
    ScrollBarCornerFiller::install(this);

    // Style
    this->setStyleSheet(ContextManager::theme()->getTableTheme() +
                        "QTableWidget {border-top:0;border-left:0;border-right:0;}");

    // Corner widget for displaying all rows or only the rows used, covering the corner button
    _cornerWidget = new TableCornerWidget(this);
    connect(_cornerWidget, SIGNAL(usedRowsOnlyChanged(bool)), this, SLOT(onUsedRowsOnlyChanged(bool)));
    connect(_cornerWidget, SIGNAL(addClicked()), this, SLOT(onAddClicked()));
    this->verticalHeader()->setMinimumWidth(_cornerWidget->sizeHint().width());
}

void TableWidget::clear()
{
    // The model deletes the items of the removed columns
    // (much faster than deleting them one by one, each deletion searching the item in the model)
    this->setColumnCount(0);
    _columnIds.clear();
    _listColors.clear();
}

void TableWidget::setColumns(QStringList titles, QList<EltID> ids)
{
    // All columns are created at once: a column inserted one by one makes the headers
    // compute again their size from the text of all sections
    this->setColumnCount(ids.count());
    QColor color = ContextManager::theme()->getColor(ThemeManager::LIST_TEXT);
    _columnIds.clear();
    _listColors.clear();
    for (int column = 0; column < ids.count(); column++)
    {
        for (int i = 0; i < this->rowCount(); i++)
            this->setItem(i, column, new QTableWidgetItem());
        QTableWidgetItem * headerItem = new QTableWidgetItem(titles[column]);
        headerItem->setForeground(color);
        this->setHorizontalHeaderItem(column, headerItem);
        _listColors << color;

        // Keep the id somewhere
        EltID id = ids[column];
        if (id.typeElement == elementInstGen)
            id.typeElement = elementInst;
        if (id.typeElement == elementInstSmplGen)
            id.typeElement = elementInstSmpl;
        if (id.typeElement == elementPrstGen)
            id.typeElement = elementPrst;
        if (id.typeElement == elementPrstInstGen)
            id.typeElement = elementPrstInst;
        _columnIds << id;
        this->model()->setHeaderData(column, Qt::Horizontal, QVariant::fromValue(id), Qt::UserRole);
    }
}

EltID TableWidget::getID(int column)
{
    return _columnIds.count() > column ? _columnIds[column] : EltID();
}

TableRow TableWidget::describeRow(AttributeType champ, TableRow::Group group, bool isAlternate, bool isPrst)
{
    TableRow row;
    row.champ = champ;
    row.editor = TableRow::EDITOR_NUMBER;
    row.decimals = 0;
    row.isFixed = false;
    row.isAttenuation = false;
    row.group = group;
    row.isAlternate = isAlternate;
    row.label = champ == champ_unknown ? "" : Attribute::getDescription(champ, isPrst);

    switch (champ)
    {
    case champ_keyRange:
        row.editor = TableRow::EDITOR_KEY_RANGE;
        break;
    case champ_velRange:
        row.editor = TableRow::EDITOR_VELOCITY_RANGE;
        break;
    case champ_sampleModes:
        row.editor = TableRow::EDITOR_LOOP_MODE;
        break;
    case champ_overridingRootKey: case champ_keynum:
        row.editor = TableRow::EDITOR_KEY;
        break;
    case champ_byOriginalPitch:
        row.editor = TableRow::EDITOR_KEY;
        row.isFixed = true;
        break;
    case champ_dwLength: case champ_dwStartLoop:
        row.editor = TableRow::EDITOR_TEXT;
        row.isFixed = true;
        break;
    case champ_initialAttenuation:
        row.isAttenuation = true;
        break;
    default:
        break;
    }
    if (row.editor == TableRow::EDITOR_NUMBER)
        row.decimals = Attribute::getDecimals(champ, isPrst);

    return row;
}

QString TableWidget::getGroupName(TableRow::Group group)
{
    switch (group)
    {
    case TableRow::GROUP_GENERAL:
        return tr("General");
    case TableRow::GROUP_TUNING:
        return tr("Tuning");
    case TableRow::GROUP_FILTER:
        return tr("Filter");
    case TableRow::GROUP_VOLUME_ENVELOPE:
        return tr("Volume envelope");
    case TableRow::GROUP_MODULATION_ENVELOPE:
        return tr("Modulation envelope");
    case TableRow::GROUP_LFOS:
        return tr("LFOs");
    case TableRow::GROUP_OTHER:
        return tr("Other");
    case TableRow::GROUP_SAMPLE:
        return tr("Sample");
    }
    return "";
}

void TableWidget::setRows(TableRowGroups groups, bool isPrst)
{
    // One group out of two has the alternate background
    _rows.clear();
    for (int i = 0; i < groups.count(); i++)
        foreach (AttributeType champ, groups[i].second)
            _rows << describeRow(champ, groups[i].first, i % 2 == 1, isPrst);

    // Vertical header, the fixed rows with another style
    QColor fixedColor = ThemeManager::mix(ContextManager::theme()->getColor(ThemeManager::LIST_TEXT),
                                          ContextManager::theme()->getColor(ThemeManager::LIST_BACKGROUND), 0.35);
    QFont font(this->font().family(), this->font().pointSize() - 1, QFont::Normal, true);
    this->setRowCount(_rows.count() + 1);
    for (int i = 0; i < _rows.count(); i++)
    {
        QTableWidgetItem * item = new QTableWidgetItem(_rows[i].label);
        if (_rows[i].isFixed)
        {
            item->setFont(font);
            item->setForeground(fixedColor);
        }
        this->setVerticalHeaderItem(i + 1, item);
    }

    // Display mode
    _usedRowsOnly = ContextManager::configuration()->getValue(
                ConfManager::SECTION_DISPLAY, isPrst ? "table_used_rows_prst" : "table_used_rows_inst", false).toBool();
    _cornerWidget->setUsedRowsOnly(_usedRowsOnly);
    _cornerWidget->setAddEnabled(false);
}

QString TableWidget::getUsedRowsConfigKey()
{
    return this->isInstrumentLevel() ? "table_used_rows_inst" : "table_used_rows_prst";
}

void TableWidget::setRowLabel(AttributeType champ, QString label)
{
    int row = getRow(champ);
    if (row < 1)
        return;
    _rows[row - 1].label = label;
    this->verticalHeaderItem(row)->setText(label);
}

AttributeType TableWidget::getChamp(int row)
{
    return getRowDescription(row).champ;
}

int TableWidget::getRow(AttributeType champ)
{
    for (int i = 0; i < _rows.count(); i++)
        if (_rows[i].champ == champ)
            return i + 1;
    return -1;
}

const TableRow &TableWidget::getRowDescription(int row)
{
    if (row >= 1 && row <= _rows.count())
        return _rows[row - 1];
    return _unknownRow;
}

bool TableWidget::isRowUsed(int row)
{
    if (_tableDelegate->hasModDisplay(row))
        return true;
    for (int column = 0; column < this->columnCount(); column++)
    {
        QTableWidgetItem * cell = this->item(row, column);
        if (cell != nullptr && (!cell->text().isEmpty() || !cell->data(Qt::UserRole).isNull()))
            return true;
    }
    return false;
}

void TableWidget::updateRowVisibility(bool multiGlobal, bool keepVisibleRows)
{
    _multiGlobal = multiGlobal;
    bool hiddenRows = false;
    for (int row = 1; row < this->rowCount(); row++)
    {
        const TableRow &description = getRowDescription(row);
        bool isVisible;
        if (description.isFixed)
        {
            // Information about the samples: not for several instruments and only with all rows
            isVisible = !_usedRowsOnly && !multiGlobal;
        }
        else if (!_usedRowsOnly)
            isVisible = true;
        else
        {
            isVisible = (keepVisibleRows && !this->isRowHidden(row)) ||
                        _addedChamps.contains(description.champ) ||
                        isRowUsed(row);
            hiddenRows |= !isVisible;
        }
        this->setRowHidden(row, !isVisible);
    }
    this->setRowHidden(0, true);
    _cornerWidget->setAddEnabled(hiddenRows);
}

void TableWidget::onUsedRowsOnlyChanged(bool usedRowsOnly)
{
    if (usedRowsOnly == _usedRowsOnly)
        return;
    _usedRowsOnly = usedRowsOnly;
    ContextManager::configuration()->setValue(ConfManager::SECTION_DISPLAY, getUsedRowsConfigKey(), usedRowsOnly);
    _addedChamps.clear(); // The rows added with "+" are forgotten
    updateRowVisibility(_multiGlobal, false);

    // Keep the current cell in view
    if (this->currentIndex().isValid() && !this->isRowHidden(this->currentIndex().row()))
        this->scrollTo(this->currentIndex());
}

void TableWidget::onAddClicked()
{
    // Hidden rows, grouped
    QMenu menu(this);
    QMenu * groupMenu = nullptr;
    TableRow::Group currentGroup = TableRow::GROUP_GENERAL;
    for (int row = 1; row < this->rowCount(); row++)
    {
        const TableRow &description = getRowDescription(row);
        if (!this->isRowHidden(row) || description.isFixed)
            continue;
        if (groupMenu == nullptr || description.group != currentGroup)
        {
            currentGroup = description.group;
            groupMenu = menu.addMenu(getGroupName(currentGroup));
        }
        QAction * action = groupMenu->addAction(description.label);
        action->setData(row);
    }
    if (groupMenu == nullptr)
        return;

    QAction * action = menu.exec(_cornerWidget->getAddMenuPosition());
    if (action != nullptr)
        showAddedRow(action->data().toInt());
}

void TableWidget::showAddedRow(int row)
{
    _addedChamps << getChamp(row);
    updateRowVisibility(_multiGlobal, true);

    // Select the new row in the columns currently selected
    QList<int> columns;
    foreach (QModelIndex index, this->selectedIndexes())
        if (!columns.contains(index.column()))
            columns << index.column();
    if (columns.isEmpty())
    {
        this->scrollTo(this->model()->index(row, 0));
        return;
    }
    std::sort(columns.begin(), columns.end());
    QItemSelection selection;
    foreach (int column, columns)
        selection.select(this->model()->index(row, column), this->model()->index(row, column));
    this->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
    this->selectionModel()->setCurrentIndex(this->model()->index(row, columns.first()), QItemSelectionModel::NoUpdate);
    this->scrollTo(this->model()->index(row, columns.first()));
}

void TableWidget::updateGeometries()
{
    QTableWidget::updateGeometries();

    // The corner widget covers the corner button (the style, applied in the constructor, calls this function before its creation)
    if (_cornerWidget != nullptr)
    {
        QRect rect(this->frameWidth(), this->frameWidth(),
                   this->verticalHeader()->isVisible() ? this->verticalHeader()->width() : 0,
                   this->horizontalHeader()->isVisible() ? this->horizontalHeader()->height() : 0);
        _cornerWidget->setGeometry(rect);
        _cornerWidget->raise();
    }
}

void TableWidget::setEnlighted(int colonne, bool isEnlighted)
{
    if (colonne >= this->columnCount())
        return;

    if (isEnlighted)
        _listColors[colonne] = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND);
    else
        _listColors[colonne] = ContextManager::theme()->getColor(ThemeManager::LIST_TEXT);

    _timer->start(30);
}

void TableWidget::updateColors()
{
    int minChange = 40;
    bool toutPareil = true;
    for (int i = 0; i < this->columnCount(); i++)
    {
        if (this->horizontalHeaderItem(i))
        {
            QColor couleur1 = this->horizontalHeaderItem(i)->foreground().color();
            QColor couleur2 = _listColors.at(i);
            if (couleur1 != couleur2)
            {
                int deltaRouge = qMax(-minChange, qMin(minChange, couleur2.red() - couleur1.red()));
                int deltaVert = qMax(-minChange, qMin(minChange, couleur2.green() - couleur1.green()));
                int deltaBleu = qMax(-minChange, qMin(minChange, couleur2.blue() - couleur1.blue()));
                couleur1.setRed(couleur1.red() + deltaRouge);
                couleur1.setGreen(couleur1.green() + deltaVert);
                couleur1.setBlue(couleur1.blue() + deltaBleu);
                this->horizontalHeaderItem(i)->setForeground(couleur1);
            }
            if (couleur1 != couleur2)
                toutPareil = false;
        }
    }
    if (toutPareil)
        _timer->stop();
}

void TableWidget::removeColumn(int column)
{
    QTableWidget::removeColumn(column);
    _listColors.removeAt(column);
    _columnIds.removeAt(column);
}

void TableWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_C && (event->modifiers() & Qt::ControlModifier))
    {
        copy();
    }
    else if (event->key() == Qt::Key_V && (event->modifiers() & Qt::ControlModifier))
    {
        if (!selectedItems().isEmpty())
            paste();
    }
    else if (event->key() == Qt::Key_Backspace || event->key() == Qt::Key_Delete)
    {
        // Delete the cell(s)
        if (!selectedItems().isEmpty())
            deleteCells();
    }
    else if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        // Key enter or space: enter the cell
        if (this->state() != QAbstractItemView::EditingState && !selectedItems().isEmpty())
        {
            QTableWidgetItem * item = selectedItems()[0];
            this->edit(this->model()->index(item->row(), item->column()));
        }
    }
    else if (event->key() == Qt::Key_X && (event->modifiers() & Qt::ControlModifier))
    {
        copy();
        deleteCells();
    }
    else if (event->key() == Qt::Key_Tab)
    {
        QModelIndex index = this->currentIndex();
        bool editing = _tableDelegate->isEditing();

        QTableWidget::keyPressEvent(event);

        if (editing)
        {
            // Otherwise the next cell is selected
            this->setCurrentIndex(index);

            // Otherwise we lose the focus if we use the mouse in the combobox
            this->setFocus();
        }
    }
    else
    {
        QTableWidget::keyPressEvent(event);
    }
}

void TableWidget::wheelEvent(QWheelEvent * event)
{
    if (event->modifiers() == Qt::ShiftModifier)
    {
        event->setModifiers(Qt::NoModifier); // Otherwise it moves too fast
        QApplication::sendEvent(this->horizontalScrollBar(), event);
    }
    else
        QTableWidget::wheelEvent(event);
}

void TableWidget::commitData(QWidget *editor)
{
    emit actionBegin();
    QTableWidget::commitData(editor);

    QVariant value = model()->data(currentIndex(), Qt::EditRole).toString();
    int curRow = currentIndex().row();
    int curCol = currentIndex().column();
    QItemSelectionRange isr;

    foreach (isr, selectionModel()->selection())
    {
        for (int row = isr.top(); row <= isr.bottom(); row++)
        {
            // Hidden rows are not part of the visible selection
            if (this->isRowHidden(row))
                continue;

            for (int col = isr.left(); col <= isr.right(); col++)
            {
                if (!(curRow == row && curCol == col))
                {
                    const QModelIndex idx = this->model()->index(row, col);

                    if (this->isInstrumentLevel())
                    {
                        // Copy the data but not in grayed columns
                        if (!this->isGrayed(row))
                        {
                            if (isLoopModeRow(curRow))
                            {
                                if (isLoopModeRow(row))
                                {
                                    // Copy the data in UserRole
                                    model()->setData(idx, model()->data(currentIndex(), Qt::UserRole), Qt::UserRole);
                                }
                                else
                                {
                                    // Copy from the loop combobox to a regular cell => do nothing
                                }
                            }
                            else
                            {
                                if (isLoopModeRow(row))
                                {
                                    // Copy to a regular cell to the loop combobox => do nothing
                                }
                                else
                                {
                                    model()->setData(idx, value, Qt::EditRole);
                                }
                            }

                        }
                    }
                    else
                        model()->setData(idx, value, Qt::EditRole); // simple case
                }
            }
        }
    }
    emit actionFinished();
}

void TableWidget::setLoopModeImage(int row, int column, int loopModeValue)
{
    this->item(row, column)->setData(Qt::UserRole, loopModeValue >= 0 && loopModeValue < 4 ? loopModeValue : QVariant());
}

void TableWidget::copy()
{
    if (selectedItems().isEmpty())
    {
        // no items selected
        QApplication::clipboard()->setText("");
    }
    else
    {
        // Selected items
        // They may not be contiguous!
        QModelIndexList indexes = selectionModel()->selectedIndexes();

        // Row 0 is for selection, the hidden rows are not part of the visible selection
        int indexNumber = static_cast<int>(indexes.size());
        for (int i = indexNumber - 1; i >= 0; i--)
            if (indexes.at(i).row() == 0 || this->isRowHidden(indexes.at(i).row()))
                indexes.removeAt(i);
        if (indexes.isEmpty())
        {
            QApplication::clipboard()->setText("");
            return;
        }

        QMap<int, QMap<int, QString> > mapText;
        foreach (QModelIndex index, indexes)
        {
            QString text = model()->data(index).toString();

            // Maybe data comes from the UserRole (loopmode?)
            if (!model()->data(index, Qt::UserRole).isNull())
                text = QString::number(model()->data(index, Qt::UserRole).toInt());

            // "!" stands for "erase", empty cell in the selection
            if (text.isEmpty())
                text = "!";
            mapText[index.row()][index.column()] = text;
        }

        int minRow = mapText.keys().first();
        int maxRow = mapText.keys().last();

        int minCol = -1;
        int maxCol = -1;
        QMap<int, QString> mapTmp;
        foreach (mapTmp, mapText.values())
        {
            int minColTmp = mapTmp.keys().first();
            int maxColTmp = mapTmp.keys().last();
            if (minCol == -1)
                minCol = minColTmp;
            else
                minCol = qMin(minCol, minColTmp);
            if (maxCol == -1)
                maxCol = maxColTmp;
            else
                maxCol = qMax(maxCol, maxColTmp);
        }

        QString selected_text;
        for (int numRow = minRow; numRow <= maxRow; numRow++)
        {
            if (numRow != minRow)
                selected_text += "\n";

            for (int numCol = minCol; numCol <= maxCol; numCol++)
            {
                if (numCol != minCol)
                    selected_text += "\t";

                QString text = mapText[numRow][numCol];
                // "?" stands for "no change", this cell was not present in the selection
                if (text.isEmpty())
                    text = "?";
                selected_text += text;
            }
        }

        QApplication::clipboard()->setText(selected_text);
    }
}

void TableWidget::paste()
{
    emit actionBegin();
    QString selected_text = qApp->clipboard()->text();
    QStringList cells = selected_text.split(QRegularExpression("[\n\t]"));

    int cellrows = selected_text.count('\n') + 1;
    int cellcols = cells.size() / cellrows;
    if (cells.size() != cellrows * cellcols)
    {
        // error, uneven number of columns, probably bad data
        //QMessageBox::critical(this, "Error", "Invalid clipboard data, unable to perform paste operation.");
        return;
    }

    // Paste from the top left corner of the selected items
    QModelIndexList indexes = selectionModel()->selectedIndexes();
    int minRow = -1;
    int minCol = -1;
    foreach (QModelIndex modelIndex, indexes)
    {
        if (minRow == -1)
            minRow = modelIndex.row();
        else
            minRow = qMin(minRow, modelIndex.row());
        if (minCol == -1)
            minCol = modelIndex.column();
        else
            minCol = qMin(minCol, modelIndex.column());
    }

    // First row is for selection, no paste here
    if (minRow < 1)
        minRow = 1;

    int currentRow, currentCol;
    for (int indRow = 0; indRow < cellrows; indRow++)
    {
        currentRow = indRow + minRow;
        for (int indCol = 0; indCol < cellcols; indCol++)
        {
            currentCol = indCol + minCol;
            const QModelIndex idx = this->model()->index(currentRow, currentCol);
            QString text = cells.takeFirst();
            if (text != "?")
            {
                if (text == "!")
                    text = "";

                if (this->isInstrumentLevel())
                {
                    if (isLoopModeRow(currentRow))
                    {
                        bool ok;
                        int val = text.toInt(&ok);
                        if (ok && (val >= -1 && val <= 3))
                            setLoopModeImage(currentRow, currentCol, val);
                    }
                    else if (!isGrayed(currentRow))
                        model()->setData(idx, text, Qt::EditRole);
                }
                else
                    model()->setData(idx, text, Qt::EditRole); // Simple case
            }
        }
    }
    emit actionFinished();
}

void TableWidget::deleteCells()
{
    emit actionBegin();
    QList<QTableWidgetItem*> listItems = selectedItems();
    foreach (QTableWidgetItem * item, listItems)
    {
        // Hidden rows are not part of the visible selection
        if (this->isRowHidden(item->row()))
            continue;
        item->setText("");
        item->setData(Qt::UserRole, QVariant());
    }
    emit actionFinished();
}

void TableWidget::onSectionDoubleClicked(int index)
{
    if (index >= 0) // Avoid a double click in the empty area
    {
        EltID id = getID(index);
        openElement(id);
    }
}

void TableWidget::onItemSelectionChanged()
{
    // Problematic case: background color when the first loopmode cell is selected
    // The highlight color must be displayed along with the hatching pattern
    // Only if ONE instrument is displayed
    if (_columnIds.empty())
        return;
    if (_columnIds[0].typeElement != elementInst)
        return;
    if (_columnIds.count() > 1 && _columnIds[1].typeElement != elementInstSmpl)
        return;

    int loopRow = getRow(champ_sampleModes);
    if (loopRow < 1 || this->item(loopRow, 0) == nullptr)
        return;
    QTableWidgetItem * loopCell = this->item(loopRow, 0);
    if (loopCell->isSelected())
        loopCell->setBackground(ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND));
    else if (loopCell->background() == ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND))
    {
        QColor color = ContextManager::theme()->getColor(ThemeManager::LIST_BACKGROUND);
        QColor alternateColor = ContextManager::theme()->getColor(ThemeManager::LIST_ALTERNATIVE_BACKGROUND);
        bool alternate = getRowDescription(loopRow).isAlternate;
        QBrush brush(alternate ? TableWidget::getPixMap(alternateColor, color) : TableWidget::getPixMap(color, alternateColor));
        loopCell->setBackground(brush);
    }
}

QPixmap TableWidget::getPixMap(QColor backgroundColor, QColor dotColor)
{
    QPixmap pix(4, 4);
    QPainter painter(&pix);
    painter.fillRect(0, 0, 4, 4, backgroundColor);
    painter.setPen(dotColor);
    painter.drawPoint(3, 0);
    painter.drawPoint(2, 1);
    painter.drawPoint(1, 2);
    painter.drawPoint(0, 3);
    return pix;
}

void TableWidget::resetModDisplay()
{
    _tableDelegate->resetModDisplay();
}

void TableWidget::updateModDisplay(int column, QList<int> rows)
{
    _tableDelegate->updateModDisplay(column, rows);
}

void TableWidget::selectCells(EltID id, QList<AttributeType> attributes)
{
    int numCol = _columnIds.indexOf(id);
    if (numCol < 0 && numCol >= this->columnCount())
        return;

    int selectionNumber = 0;
    this->blockSignals(true);
    foreach (AttributeType attribute, attributes)
    {
        if (attribute == champ_startAddrsCoarseOffset)
            attribute = champ_startAddrsOffset;
        else if (attribute == champ_endAddrsCoarseOffset)
            attribute = champ_endAddrsOffset;
        else if (attribute == champ_startloopAddrsCoarseOffset)
            attribute = champ_startloopAddrsOffset;
        else if (attribute == champ_endloopAddrsCoarseOffset)
            attribute = champ_endloopAddrsOffset;

        int numRow = getRow(attribute);
        if (numRow >= 0 && numRow < this->rowCount())
        {
            this->selectionModel()->select(this->model()->index(numRow, numCol),
                                           selectionNumber == 0 ? QItemSelectionModel::ClearAndSelect : QItemSelectionModel::Select);
            selectionNumber++;
        }
    }
    this->blockSignals(false);
}

bool TableWidget::isGrayed(int numRow)
{
    return getRowDescription(numRow).isFixed;
}

bool TableWidget::isLoopModeRow(int numRow)
{
    return getRowDescription(numRow).editor == TableRow::EDITOR_LOOP_MODE;
}
