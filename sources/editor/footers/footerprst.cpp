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

#include "footerprst.h"
#include "ui_footerprst.h"
#include "soundfontmanager.h"
#include "contextmanager.h"
#include "utils.h"
#include <QKeyEvent>
#include <QHelpEvent>
#include <QInputMethodEvent>
#include <QLineEdit>
#include <QRegularExpression>
#include <QStyleOptionSpinBox>
#include <QTextCharFormat>
#include <QToolTip>

FooterPrst::FooterPrst(QWidget *parent) :
    AbstractFooter(parent),
    _initializing(false),
    _isLsbRequested(false),
    ui(new Ui::FooterPrst)
{
    ui->setupUi(this);

    // Initialization of spinBoxes
    ui->spinBank->init(this);
    ui->spinPreset->init(this);
    ui->spinBank->setStyleSheet("QSpinBox{margin-top: 1px;}");
    ui->spinPreset->setStyleSheet("QSpinBox{margin-top: 1px;}");

    // Bank LSB, shown only if it is used or requested
    ui->pushLsb->setToolTip(tr("Use the bank LSB (MIDI controller 32): this feature may not be supported everywhere."));
    QFont font = ui->pushLsb->font();
    font.setBold(true);
    font.setPointSizeF(0.85 * font.pointSizeF());
    ui->pushLsb->setFont(font);
    ThemeManager * theme = ContextManager::theme();
    ui->pushLsb->setStyleSheet("QPushButton{background-color:" + theme->getColor(ThemeManager::BUTTON_BACKGROUND).name() +
                               ";color:" + theme->getColor(ThemeManager::BUTTON_TEXT).name() +
                               ";border-radius:3px;padding:3px 6px}"
                               "QPushButton:hover{background-color:" +
                               theme->getColor(ThemeManager::BUTTON_BACKGROUND, ThemeManager::HOVERED).name() +
                               ";color:" + theme->getColor(ThemeManager::BUTTON_TEXT).name() + "}");
    connect(ui->pushLsb, SIGNAL(clicked()), this, SLOT(onShowLsb()));
}

FooterPrst::~FooterPrst()
{
    delete ui;
}

void FooterPrst::updateInterface()
{
    _initializing = true;
    IdList previousParentIds = _currentParentIds;
    _currentParentIds = _currentIds.getSelectedIds(elementPrst);

    // With another preset, the LSB is hidden again if it has not been used
    if (_currentParentIds != previousParentIds)
        _isLsbRequested = false;

    // Bank LSB
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    bool isLsbVisible = _isLsbRequested || (!_currentParentIds.empty() && sf2->isBankLsbUsed(_currentParentIds[0]));
    ui->spinBank->setLsbVisible(isLsbVisible);
    ui->pushLsb->setVisible(!isLsbVisible);

    // Bank and preset values
    if (_currentParentIds.count() == 1)
    {
        ui->spinBank->setEnabled(true);
        ui->spinPreset->setEnabled(true);

        EltID id = _currentParentIds.first();
        ui->spinBank->showBank(sf2->get(id, champ_wBank).wValue);
        ui->spinPreset->setValue(sf2->get(id, champ_wPreset).wValue);
        ui->labelPercussion->setVisible(isDrumBank(sf2->get(id, champ_wBank).wValue, sf2->getFormat(id.indexSf2)));
    }
    else
    {
        // Check if the bank is the same in the selection
        bool sameNumber = true;
        int tmp = -1;
        foreach (EltID id, _currentParentIds)
        {
            int number = sf2->get(id, champ_wBank).wValue;
            if (tmp == -1)
                tmp = number;
            else if (tmp != number)
            {
                sameNumber = false;
                break;
            }
        }
        ui->spinBank->setEnabled(sameNumber);
        if (sameNumber)
            ui->spinBank->showBank(tmp);

        // Check if the preset is the same in the selection
        sameNumber = true;
        tmp = -1;
        foreach (EltID id, _currentParentIds)
        {
            int number = sf2->get(id, champ_wPreset).wValue;
            if (tmp == -1)
                tmp = number;
            else if (tmp != number)
            {
                sameNumber = false;
                break;
            }
        }
        ui->spinPreset->setEnabled(sameNumber);
        if (sameNumber)
            ui->spinPreset->setValue(tmp);

        // Hide the percussion label
        ui->labelPercussion->hide();
    }

    _initializing = false;
}

void FooterPrst::onShowLsb()
{
    _isLsbRequested = true;
    updateInterface();
    ui->spinBank->setFocus();
    ui->spinBank->setActivePart(BankSpinBox::partLsb);
}

void FooterPrst::spinUpDown(int steps, SpinBox *spin)
{
    if (_initializing || _currentParentIds.empty() || steps == 0)
        return;

    _initializing = true;
    if (spin == ui->spinBank)
        this->setBank(steps > 0 ? 1 : -1);
    else
        this->setPreset(ui->spinPreset->value(), steps > 0 ? 1 : -1);
    _initializing = false;
}

QList<int> FooterPrst::getUsedPresetsForBank(int sf2Index, quint16 wBank)
{
    QList<int> ret;
    EltID id(elementPrst, sf2Index);
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    foreach (int i, sf2->getSiblings(id))
    {
        id.indexElt = i;
        if (_currentParentIds.contains(id))
            continue;
        if (sf2->get(id, champ_wBank).wValue == wBank)
            ret << sf2->get(id, champ_wPreset).wValue;
    }
    return ret;
}

void FooterPrst::setBank(int upDown)
{
    if (_currentParentIds.empty())
        return;

    // Next bank available in the direction, if any
    int bank = ui->spinBank->value();
    do
    {
        bank = ui->spinBank->nextBank(bank, upDown);
        if (bank == -1)
            return;
    }
    while (!isBankAvailable(static_cast<quint16>(bank)));

    // Update the GUI
    ui->spinBank->showBank(static_cast<quint16>(bank));
    ui->labelPercussion->setVisible(isDrumBank(bank, SoundfontManager::getInstance()->getFormat(_currentParentIds.first().indexSf2)));
}

bool FooterPrst::isBankAvailable(quint16 wBank)
{
    // Current sf2
    if (_currentParentIds.empty())
        return false;
    int indexSf2 = _currentParentIds[0].indexSf2;

    // Is it possible to change the bank of all current ids?
    QList<int> usePresets = getUsedPresetsForBank(indexSf2, wBank);
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    foreach (EltID id, _currentParentIds)
        if (usePresets.contains(sf2->get(id, champ_wPreset).wValue))
            return false;

    return true;
}

QList<int> FooterPrst::getUsedBanksForPreset(int sf2Index, quint16 wPreset)
{
    QList<int> ret;
    EltID id(elementPrst, sf2Index);
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    foreach (int i, sf2->getSiblings(id))
    {
        id.indexElt = i;
        if (_currentParentIds.contains(id))
            continue;
        if (sf2->get(id, champ_wPreset).wValue == wPreset)
            ret << sf2->get(id, champ_wBank).wValue;
    }
    return ret;
}

void FooterPrst::setPreset(quint16 currentValue, int upDown)
{
    if (_currentParentIds.empty())
        return;

    // Desired preset
    quint16 desiredValue = currentValue;
    if (upDown < 0 && desiredValue > 0)
        desiredValue--;
    if (upDown > 0 && desiredValue < 127)
        desiredValue++;

    // Find the preset to set, according to the collision resolution method
    while (!isPresetAvailable(desiredValue))
    {
        bool nothingFound = false;
        if (upDown == 0)
            nothingFound = true;
        else if (upDown > 0)
        {
            if (desiredValue == 127) // Max is 127
                nothingFound = true;
            else
                desiredValue++;
        }
        else if (upDown < 0)
        {
            if (desiredValue == 0)
                nothingFound = true;
            else
                desiredValue--;
        }

        if (nothingFound)
        {
            desiredValue = currentValue;
            break;
        }
    }

    // Update the GUI
    ui->spinPreset->setValue(desiredValue);
}

bool FooterPrst::isPresetAvailable(quint16 wPreset)
{
    // Current sf2
    if (_currentParentIds.empty())
        return false;
    int indexSf2 = _currentParentIds[0].indexSf2;

    // Is it possible to change the preset of all current ids?
    QList<int> useBanks = getUsedBanksForPreset(indexSf2, wPreset);
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    foreach (EltID id, _currentParentIds)
        if (useBanks.contains(sf2->get(id, champ_wBank).wValue))
            return false;

    return true;
}

void FooterPrst::save(SpinBox * spin)
{
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    if (_currentParentIds.empty())
        return;
    if (spin == ui->spinBank)
    {
        // Has it changed?
        quint16 previousBank = sf2->get(_currentParentIds[0], champ_wBank).wValue;
        quint16 desiredBank = ui->spinBank->value();
        if (previousBank != desiredBank)
        {
            // Save the bank if it is available
            if (isBankAvailable(desiredBank))
            {
                AttributeValue v;
                v.wValue = desiredBank;
                foreach (EltID id, _currentParentIds)
                    sf2->set(id, champ_wBank, v);
                sf2->endEditing("footerPrst");
            }
            else
            {
                // Back to the previous bank
                ui->spinBank->showBank(previousBank);
            }
        }
    }
    else
    {
        // Has it changed?
        quint16 previousPreset = sf2->get(_currentParentIds[0], champ_wPreset).wValue;
        quint16 desiredPreset = ui->spinPreset->value();
        if (previousPreset != desiredPreset)
        {
            // Save the preset if it is available
            if (isPresetAvailable(desiredPreset))
            {
                AttributeValue v;
                v.wValue = desiredPreset;
                foreach (EltID id, _currentParentIds)
                    sf2->set(id, champ_wPreset, v);
                sf2->endEditing("footerPrst");
            }
            else
            {
                // Back to the previous preset
                ui->spinPreset->setValue(previousPreset);
            }
        }
    }
}

SpinBox::SpinBox(QWidget * parent) : QSpinBox(parent)
{
    connect(this, SIGNAL(editingFinished()), this, SLOT(onEditingFinished()));
    lineEdit()->installEventFilter(this);
}

QString SpinBox::textFromValue(int value) const
{
    return QString("%1").arg(value, 3, 10, QChar('0'));
}

QSize SpinBox::sizeHint() const
{
    // Width used by the frame and the arrows with the current style
    QSize size = QSpinBox::sizeHint();
    QStyleOptionSpinBox option;
    initStyleOption(&option);
    option.rect = QRect(QPoint(0, 0), size);
    int styleWidth = size.width() - style()->subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxEditField, this).width();

    // Margins of a QLineEdit (2 pixels on each side) and cursor
    QMargins margins = lineEdit()->textMargins();
    int editWidth = getMaxTextWidth() + margins.left() + margins.right() + 4 +
                    style()->pixelMetric(QStyle::PM_TextCursorWidth, nullptr, this) + 1;
    return QSize(editWidth + styleWidth, size.height());
}

int SpinBox::getMaxTextWidth() const
{
    return getMaxNumberWidth(font());
}

int SpinBox::getMaxNumberWidth(const QFont &font)
{
    // The digits don't have the same width with all fonts
    QFontMetrics metrics(font);
    int width = 0;
    for (char digit = '0'; digit <= '9'; digit++)
        width = qMax(width, metrics.horizontalAdvance(QString(3, QChar(digit))));
    return width;
}

bool SpinBox::eventFilter(QObject * watched, QEvent * event)
{
    // Select the number clicked: being on 3 digits, it is replaced and not completed
    if (watched == lineEdit() && event->type() == QEvent::MouseButtonRelease && !lineEdit()->hasSelectedText() &&
        static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton)
        selectNumber();
    return QSpinBox::eventFilter(watched, event);
}

void SpinBox::stepBy(int steps)
{
    _footer->spinUpDown(steps, this);
}

void SpinBox::onEditingFinished()
{
    _footer->spinUpDown(0, this);
    _footer->save(this);
}

const QChar BankSpinBox::SEPARATOR = ' ';

BankSpinBox::BankSpinBox(QWidget * parent) : SpinBox(parent),
    _isLsbVisible(false),
    _maxMsb(128),
    _maxLsb(127)
{
    setRange(0, 0xFFFF);

    // The arrows enabled depend on the active part
    connect(lineEdit(), SIGNAL(cursorPositionChanged(int,int)), this, SLOT(update()));
}

void BankSpinBox::setLsbVisible(bool isVisible)
{
    if (_isLsbVisible == isVisible)
        return;
    _isLsbVisible = isVisible;
    setValue(value()); // Update the text
    updateGeometry();
}

void BankSpinBox::showBank(quint16 wBank)
{
    // A file can have any number: it must not be changed by being shown
    _maxMsb = qMax(128, wBank & 0xFF);
    _maxLsb = qMax(127, wBank >> 8);

    // The length of the text may change
    Part part = activePart();
    setValue(wBank);
    setActivePart(part);
}

int BankSpinBox::getMaxTextWidth() const
{
    int width = getMaxNumberWidth(font());
    if (_isLsbVisible)
    {
        // Font of the LSB (see updateLsbFormat): a superscript has 2/3 of the size
        QFont lsbFont = font();
        lsbFont.setBold(true);
        lsbFont.setPointSizeF(font().pointSizeF() * 2 / 3);
        width += QFontMetrics(font()).horizontalAdvance(SEPARATOR) + getMaxNumberWidth(lsbFont) + 1;
    }
    return width;
}

BankSpinBox::Part BankSpinBox::activePart() const
{
    int separator = lineEdit()->text().indexOf(SEPARATOR);
    return _isLsbVisible && separator != -1 && lineEdit()->cursorPosition() > separator ? partLsb : partMsb;
}

void BankSpinBox::setActivePart(Part part)
{
    QString text = lineEdit()->text();
    int separator = text.indexOf(SEPARATOR);
    if (!_isLsbVisible || separator == -1)
    {
        if (hasFocus())
            selectAll();
        return;
    }

    int start = (part == partMsb ? 0 : separator + 1);
    int end = (part == partMsb ? separator : text.length());
    if (hasFocus() && end > start)
        lineEdit()->setSelection(start, end - start);
    else
        lineEdit()->setCursorPosition(end);
}

int BankSpinBox::nextBank(int wBank, int upDown) const
{
    bool isLsb = (activePart() == partLsb);
    int msb = (wBank & 0xFF) + (isLsb ? 0 : upDown);
    int lsb = (wBank >> 8) + (isLsb ? upDown : 0);
    if (msb < 0 || msb > _maxMsb || lsb < 0 || lsb > _maxLsb)
        return -1;
    return lsb << 8 | msb;
}

QString BankSpinBox::textFromValue(int value) const
{
    return Utils::bankToString(value, 3, _isLsbVisible).replace('.', SEPARATOR);
}

int BankSpinBox::valueFromText(const QString &text) const
{
    // The LSB is 0 if it is not written
    return text.section(SEPARATOR, 1, 1).toInt() << 8 | text.section(SEPARATOR, 0, 0).toInt();
}

QValidator::State BankSpinBox::validate(QString &text, int &pos) const
{
    Q_UNUSED(pos)
    static const QRegularExpression regMsb("^[0-9]{0,3}$");
    static const QRegularExpression regMsbLsb("^[0-9]{0,3}( [0-9]{0,3})?$");
    if (!(_isLsbVisible ? regMsbLsb : regMsb).match(text).hasMatch() ||
        text.section(SEPARATOR, 0, 0).toInt() > _maxMsb || text.section(SEPARATOR, 1, 1).toInt() > _maxLsb)
        return QValidator::Invalid;

    // A part is being typed?
    return text.isEmpty() || text.startsWith(SEPARATOR) || text.endsWith(SEPARATOR) ? QValidator::Intermediate : QValidator::Acceptable;
}

QAbstractSpinBox::StepEnabled BankSpinBox::stepEnabled() const
{
    StepEnabled result = StepNone;
    if (nextBank(value(), 1) != -1)
        result |= StepUpEnabled;
    if (nextBank(value(), -1) != -1)
        result |= StepDownEnabled;
    return result;
}

void BankSpinBox::keyPressEvent(QKeyEvent * event)
{
    // The separator goes to the LSB (the numeric keypad gives a comma with some layouts)
    if (_isLsbVisible && !event->text().isEmpty() && QString(" .,-").contains(event->text()))
    {
        if (!lineEdit()->text().contains(SEPARATOR))
            lineEdit()->insert(SEPARATOR);
        setActivePart(partLsb);
        return;
    }

    // All the text is selected after a validation
    bool isValidation = (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter);
    Part part = activePart();
    SpinBox::keyPressEvent(event);
    if (isValidation)
        setActivePart(part);
}

void BankSpinBox::focusInEvent(QFocusEvent * event)
{
    SpinBox::focusInEvent(event);
    if (event->reason() == Qt::TabFocusReason)
        setActivePart(partMsb);
    else if (event->reason() == Qt::BacktabFocusReason)
        setActivePart(partLsb);
}

bool BankSpinBox::event(QEvent * event)
{
    // The arrows change the active part
    if (event->type() == QEvent::ToolTip)
    {
        QToolTip::showText(static_cast<QHelpEvent *>(event)->globalPos(), getToolTip(activePart()), this);
        return true;
    }
    return SpinBox::event(event);
}

void BankSpinBox::updateLsbFormat()
{
    int start = (_isLsbVisible ? lineEdit()->text().indexOf(SEPARATOR) + 1 : 0);
    QPoint lsbFormat(start, start > 0 ? lineEdit()->text().length() - start : 0);
    if (_lsbFormat == lsbFormat)
        return;

    // A QLineEdit has no function for a text with several fonts, but it accepts the formats of an input method
    QList<QInputMethodEvent::Attribute> attributes;
    if (lsbFormat.y() > 0)
    {
        QTextCharFormat format;
        format.setFontWeight(QFont::Bold);
        format.setVerticalAlignment(QTextCharFormat::AlignSuperScript); // Also smaller
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        format.setSuperScriptBaseline(42); // Slightly above the top of the other digits (50 by default)
#endif
        attributes << QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, start - lineEdit()->cursorPosition(),
                                                   lsbFormat.y(), format);
    }
    QInputMethodEvent event("", attributes);
    QCoreApplication::sendEvent(lineEdit(), &event);
    _lsbFormat = lsbFormat; // After the event, which resets it
}

bool BankSpinBox::eventFilter(QObject * watched, QEvent * event)
{
    // The LSB is written as in the tree: small, bold and at the top
    if (watched == lineEdit() && event->type() == QEvent::Paint)
        updateLsbFormat();
    else if (watched == lineEdit() && event->type() == QEvent::InputMethod)
        _lsbFormat = QPoint(-1, -1); // The formats are replaced

    // Tooltip of the part under the mouse
    if (watched == lineEdit() && event->type() == QEvent::ToolTip)
    {
        QHelpEvent * helpEvent = static_cast<QHelpEvent *>(event);
        Part part = partAt(helpEvent->pos());

        // Area of this part: the tooltip is hidden when the mouse leaves it
        QRect area(helpEvent->pos().x(), 0, 1, lineEdit()->height());
        while (area.left() > 0 && partAt(QPoint(area.left() - 1, 0)) == part)
            area.setLeft(area.left() - 1);
        while (area.right() < lineEdit()->width() && partAt(QPoint(area.right() + 1, 0)) == part)
            area.setRight(area.right() + 1);

        QToolTip::showText(helpEvent->globalPos(), getToolTip(part), lineEdit(), area);
        return true;
    }
    return SpinBox::eventFilter(watched, event);
}

BankSpinBox::Part BankSpinBox::partAt(QPoint pos) const
{
    int separator = lineEdit()->text().indexOf(SEPARATOR);
    return _isLsbVisible && separator != -1 && lineEdit()->cursorPositionAt(pos) > separator ? partLsb : partMsb;
}

QString BankSpinBox::getToolTip(Part part) const
{
    if (part == partMsb)
        return tr("Bank MSB (MIDI controller 0), 128 being for the percussion.");
    return tr("Bank LSB (MIDI controller 32).") + "\n" + tr("Many players cannot play a preset if the LSB is not 0.");
}

bool BankSpinBox::focusNextPrevChild(bool next)
{
    // Go to the other part before leaving the field
    if (_isLsbVisible && lineEdit()->text().contains(SEPARATOR) && activePart() == (next ? partMsb : partLsb))
    {
        setActivePart(next ? partLsb : partMsb);
        return true;
    }
    return SpinBox::focusNextPrevChild(next);
}
