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

#ifndef FOOTERPRST_H
#define FOOTERPRST_H

#include "abstractfooter.h"
#include <QSpinBox>

namespace Ui {
class FooterPrst;
}

class SpinBox;

class FooterPrst : public AbstractFooter
{
    Q_OBJECT

public:
    explicit FooterPrst(QWidget *parent = nullptr);
    ~FooterPrst();

    void updateInterface() override;
    void spinUpDown(int steps, SpinBox * spin);
    void save(SpinBox * spin);

private slots:
    void onShowLsb();

private:
    QList<int> getUsedPresetsForBank(int sf2Index, quint16 wBank);
    void setBank(int upDown);
    bool isBankAvailable(quint16 wBank);

    QList<int> getUsedBanksForPreset(int sf2Index, quint16 wPreset);
    void setPreset(quint16 currentValue, int upDown);
    bool isPresetAvailable(quint16 wPreset);

    IdList _currentParentIds;
    bool _initializing;
    bool _isLsbRequested; // LSB shown although it is not used
    Ui::FooterPrst *ui;
};

// SpinBox
class SpinBox : public QSpinBox
{
    Q_OBJECT

public:
    SpinBox(QWidget *parent = nullptr);
    void init(FooterPrst * footer) { _footer = footer; }
    virtual void stepBy(int steps);

    // Just enough for the widest text
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    virtual int getMaxTextWidth() const;
    static int getMaxNumberWidth(const QFont &font); // 3 digits
    QString textFromValue(int value) const override; // 3 digits
    bool eventFilter(QObject * watched, QEvent * event) override;

    // Select the number that is edited
    virtual void selectNumber() { selectAll(); }

private slots:
    void onEditingFinished();

private:
    FooterPrst * _footer;
    QList<AttributeType> _rows;
};

// SpinBox for a bank, the value being champ_wBank: MSB in the lower byte, LSB in the upper byte
// If the LSB is visible the text is "MSB LSB" and the steps change the active part, which is the one having the cursor
class BankSpinBox : public SpinBox
{
    Q_OBJECT

public:
    enum Part { partMsb, partLsb };

    BankSpinBox(QWidget *parent = nullptr);
    void setLsbVisible(bool isVisible);

    // Show a bank, the active part is kept
    void showBank(quint16 wBank);

    Part activePart() const;
    void setActivePart(Part part);

    // Bank with the active part changed, or -1 if the limit is reached
    int nextBank(int wBank, int upDown) const;

protected:
    QString textFromValue(int value) const override;
    int valueFromText(const QString &text) const override;
    QValidator::State validate(QString &text, int &pos) const override;
    StepEnabled stepEnabled() const override;
    void keyPressEvent(QKeyEvent * event) override;
    void focusInEvent(QFocusEvent * event) override;
    bool focusNextPrevChild(bool next) override;
    bool event(QEvent * event) override;
    bool eventFilter(QObject * watched, QEvent * event) override;
    int getMaxTextWidth() const override;
    void selectNumber() override { setActivePart(activePart()); }

private:
    Part partAt(QPoint pos) const; // Position in the line edit
    QString getToolTip(Part part) const;

    void updateLsbFormat();

    static const QChar SEPARATOR;
    QPoint _lsbFormat; // Start and length of the text currently formatted as an LSB

    bool _isLsbVisible;
    int _maxMsb, _maxLsb;
};

#endif // FOOTERPRST_H
