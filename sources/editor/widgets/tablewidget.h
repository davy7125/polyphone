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

#ifndef TABLEWIDGET_H
#define TABLEWIDGET_H

#include <QTableWidget>
#include <QTimer>
#include "basetypes.h"
class TableDelegate;
class TableCornerWidget;

// Description of a row of the table (the row 0, hidden, is used for selecting the columns)
struct TableRow
{
    enum EditorType
    {
        EDITOR_NUMBER,
        EDITOR_KEY,
        EDITOR_KEY_RANGE,
        EDITOR_VELOCITY_RANGE,
        EDITOR_LOOP_MODE,
        EDITOR_TEXT // Not numeric, only for the fixed rows
    };

    enum Group
    {
        GROUP_GENERAL,
        GROUP_TUNING,
        GROUP_FILTER,
        GROUP_VOLUME_ENVELOPE,
        GROUP_MODULATION_ENVELOPE,
        GROUP_LFOS,
        GROUP_OTHER,
        GROUP_SAMPLE
    };

    AttributeType champ;
    EditorType editor;
    int decimals;
    bool isFixed;       // Information about the sample, not editable
    bool isAttenuation; // Step of 0.04 dB
    Group group;
    bool isAlternate;   // One group out of two has the alternate background
    QString label;
};
typedef QList<QPair<TableRow::Group, QList<AttributeType> > > TableRowGroups;

// QTableWidget an id by column, double click triggers an event and blue effect on the header
class TableWidget : public QTableWidget
{
    Q_OBJECT

public:
    TableWidget(QWidget *parent = nullptr);
    ~TableWidget() { delete this->itemDelegate(); }
    void clear();
    void setColumns(QStringList titles, QList<EltID> ids);
    EltID getID(int column);
    void setEnlighted(int colonne, bool isEnlighted);
    void removeColumn(int column);
    void resetModDisplay();
    void updateModDisplay(int column, QList<int> rows);
    void selectCells(EltID id, QList<AttributeType> attributes);

    // Set the image corresponding to the loop mode value
    // -1 will remove the image
    void setLoopModeImage(int row, int column, int loopModeValue);

    // Association champ - ligne
    AttributeType getChamp(int row);
    int getRow(AttributeType champ);
    virtual bool isInstrumentLevel() = 0;

    // Description of a row (row 0 and rows out of range: description of champ_unknown)
    const TableRow &getRowDescription(int row);

    // True if a cell of the row has a value or is targeted by a modulator
    bool isRowUsed(int row);

    // Show or hide the rows according to the mode "all" / "used" (to call when the table is filled)
    // keepVisibleRows: the rows currently visible stay visible, so that nothing moves while editing
    void updateRowVisibility(bool multiGlobal, bool keepVisibleRows);

    static QPixmap getPixMap(QColor backgroundColor, QColor dotColor);

signals:
    void actionBegin();
    void actionFinished();
    void openElement(EltID id);

protected:
    void keyPressEvent(QKeyEvent *event);
    void wheelEvent(QWheelEvent * event);
    void updateGeometries() override;

    // Rows of the table, in their display order (called by the constructor of the subclasses)
    void setRows(TableRowGroups groups, bool isPrst);
    void setRowLabel(AttributeType champ, QString label);

protected slots:
    // Function reimplemented to fill all selected cells in the same time
    virtual void commitData(QWidget *editor);
    void onSectionDoubleClicked(int index);
    void onItemSelectionChanged();

private slots:
    void updateColors();
    void onUsedRowsOnlyChanged(bool usedRowsOnly);
    void onAddClicked();

private:
    QTimer *_timer;
    QList<QColor> _listColors;
    TableDelegate * _tableDelegate;
    QList<TableRow> _rows;
    TableRow _unknownRow;
    TableCornerWidget * _cornerWidget;
    bool _usedRowsOnly;
    bool _multiGlobal;
    QList<AttributeType> _addedChamps; // Rows added by the user in the mode "used", until the tab is closed
    bool isGrayed(int numRow);
    bool isLoopModeRow(int numRow);
    void showAddedRow(int row);
    QString getUsedRowsConfigKey();
    static TableRow describeRow(AttributeType champ, TableRow::Group group, bool isAlternate, bool isPrst);
    static QString getGroupName(TableRow::Group group);

    void copy();
    void paste();
    void deleteCells();
    QList<EltID> _columnIds;
};

#endif // TABLEWIDGET_H
