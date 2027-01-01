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

#include "editor.h"
#include "ui_editor.h"
#include <QFileInfo>
#include <QMessageBox>
#include <QVariantAnimation>
#include "contextmanager.h"
#include "treesortfilterproxy.h"
#include "soundfontmanager.h"
#include "utils.h"
#include "treemodel.h"
#include "abstractinputparser.h"
#include "customsplitter.h"
#include "solomanager.h"
#include "pageselector.h"
#include "dialogkeyboard.h"
#include "pianokeybdcustom.h"
#include "tabmanager.h"

Editor::Editor(DialogKeyboard * dialogKeyboard, EltID initialSelection) : SoundfontTab(nullptr),
    _dialogKeyboard(dialogKeyboard),
    ui(new Ui::Editor),
    _pageSelector(new PageSelector()),
    _currentElementType(elementUnknown),
    _initialSelection(initialSelection),
    _firstShow(true),
    _keyboardDisplayUpdateScheduled(false)
{
    ui->setupUi(this);

    // QSplitter so that the tree is resizable
    CustomSplitter * splitter = new CustomSplitter(this, ui->leftPart, ui->rightPart, "tree_splitter_sizes");
    QVBoxLayout * layout = dynamic_cast<QVBoxLayout *>(this->layout());
    layout->addWidget(splitter);

    // General style
    QString highlightColorBackground = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND).name();
    QString highlightColorText = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT).name();

    ui->frameSearch->setStyleSheet("QFrame{background-color:" +
                                   highlightColorBackground + "}");
    updateSearchStyle(ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT));
    ui->treeView->setStyleSheet("TreeView{border:1px solid " +
                                ContextManager::theme()->getColor(ThemeManager::BORDER).name() +
                                ";border-top:0;border-left:0;border-bottom:0}");
    ui->iconWarning->setPixmap(ContextManager::theme()->getColoredSvg(":/icons/warning.svg", QSize(64, 64), ThemeManager::WINDOW_TEXT));

    QMap<QString, QString> replacement;
    replacement["currentColor"] = ContextManager::theme()->getColor(ThemeManager::WINDOW_TEXT).name();
    replacement["secondColor"] = highlightColorBackground;
    ui->iconLogo->setPixmap(QPixmap(":/misc/polyphone.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QString resetHoverColor = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT, ThemeManager::HOVERED).name();
    ui->stackedFooter->setStyleSheet("QStackedWidget, QLabel{background-color:" +
                                     highlightColorBackground + ";color:" +
                                     highlightColorText + "}" +
                                     "QPushButton{background-color:transparent;color:" +
                                     highlightColorText +
                                     ";border:0;padding:0px 5px}" +
                                     "QPushButton:hover{color:" + resetHoverColor + "}");

    // Flash of the search field when it is called, so that it is easily spotted
    QColor flashColor = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND);
    flashColor = ContextManager::theme()->isDark(ThemeManager::HIGHLIGHTED_BACKGROUND, ThemeManager::HIGHLIGHTED_TEXT) ?
                     flashColor.darker(150) : flashColor.lighter(150);
    _searchAnimation = new QVariantAnimation(this);
    _searchAnimation->setStartValue(flashColor);
    _searchAnimation->setEndValue(ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT));
    _searchAnimation->setDuration(400);
    _searchAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(_searchAnimation, SIGNAL(valueChanged(QVariant)), this, SLOT(onSearchAnimationValueChanged(QVariant)));

    // List of possible pages
    QList<Page *> pages = _pageSelector->getAllPages();
    foreach (Page * page, pages)
        ui->stackedMain->addWidget(page);

    // Reactions
    foreach (Page * page, pages)
    {
        // When the selection changed in the tree
        connect(page, SIGNAL(selectedIdsChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));

        // When "space" is pressed in the tree
        connect(ui->treeView, SIGNAL(spacePressed()), page, SLOT(onSpacePressed()));

        // When the rootkey of a sample changed
        connect(page, SIGNAL(rootKeyChanged(int)), this, SLOT(onRootKeyChanged(int)));

        // When a page is hidden
        connect(page, SIGNAL(pageHidden()), this, SLOT(onPageHidden()));
    }

    // Propagation of the selection
    connect(ui->footerSf2, SIGNAL(selectedIdsChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));
    connect(ui->footerOverview, SIGNAL(selectedIdsChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));
    connect(ui->footerLinkedTo, SIGNAL(selectedIdsChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));
    connect(ui->footerPrst, SIGNAL(selectedIdsChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));
    connect(ui->treeView, SIGNAL(selectionChanged(IdList)), this, SLOT(onSelectionChanged(IdList)));
    connect(ui->treeView, SIGNAL(selectionChanged(IdList)), ui->toolBar, SLOT(onSelectionChanged(IdList)));

    // Toolbar connections
    connect(ui->toolBar, SIGNAL(displayOptionChanged(int)), this, SLOT(displayOptionChanged(int)));
    connect(ui->toolBar, SIGNAL(keyboardDisplayChanged(bool)), this, SIGNAL(keyboardDisplayChanged(bool)));
    connect(ui->toolBar, SIGNAL(recorderDisplayChanged(bool)), this, SIGNAL(recorderDisplayChanged(bool)));
    connect(ui->toolBar, SIGNAL(midiPlayerDisplayChanged(bool)), this, SIGNAL(midiPlayerDisplayChanged(bool)));
    connect(ui->toolBar, SIGNAL(selectionChanged(IdList)), ui->treeView, SLOT(onSelectionChanged(IdList)));

    // Other
    connect(SoundfontManager::getInstance(), SIGNAL(parameterForCustomizingKeyboardChanged()), this, SLOT(customizeKeyboard()));
    connect(SoundfontManager::getInstance(), SIGNAL(editingDone(QString, QList<int>)), this, SLOT(onEditingDone(QString, QList<int>)));
    connect(SoundfontManager::getInstance(), SIGNAL(errorEncountered(QString)), this, SLOT(onErrorEncountered(QString)));
    connect(this, SIGNAL(processKeyMainThread(int,int,int)), this, SLOT(onProcessKeyMainThread(int,int,int)));
    ui->editFilter->installEventFilter(this);

    // Filter of the tree, applied once when several characters are typed quickly
    _filterTimer.setSingleShot(true);
    _filterTimer.setInterval(150);
    connect(ui->editFilter, &QLineEdit::textChanged, this, [this]() { _filterTimer.start(); });
    connect(&_filterTimer, &QTimer::timeout, this, &Editor::applyFilter);

    // Display of the virtual keyboard: file name, elements displayed in the tree (updated by applyFilter)
    connect(this, &SoundfontTab::tabTitleChanged, this, &Editor::scheduleKeyboardDisplayUpdate);
    connect(this, &SoundfontTab::filePathChanged, this, &Editor::scheduleKeyboardDisplayUpdate);
}

Editor::~Editor()
{
    delete ui;
    delete _pageSelector;
}

void Editor::tabInitializing(QString filename)
{
    ui->toolBar->disable();
    ui->rotatingSpinner->startAnimation();
    ui->labelFileName->setText(filename);
}

void Editor::tabInError(QString errorMessage)
{
    // Display the error
    ui->labelReason->setText(errorMessage);
    ui->stackedMain->setCurrentWidget(ui->pageError);
}

void Editor::tabInitialized(int indexSf2)
{
    // Page first displayed for the instruments or presets, according to the startup view
    if (_initialSelection.typeElement == elementUnknown)
    {
        switch (ContextManager::configuration()->getValue(ConfManager::SECTION_DISPLAY, "startup_view", 0).toInt())
        {
        case 7: // First instrument, ranges
            _pageSelector->setLastPage(elementInst, _pageSelector->getPages(elementInst)[1]);
            break;
        case 8: // First instrument, envelopes
            _pageSelector->setLastPage(elementInst, _pageSelector->getPages(elementInst)[2]);
            break;
        case 10: // First instrument, timbre
            _pageSelector->setLastPage(elementInst, _pageSelector->getPages(elementInst)[3]);
            break;
        case 9: // First preset, ranges
            _pageSelector->setLastPage(elementPrst, _pageSelector->getPages(elementPrst)[1]);
            break;
        default: // Table
            break;
        }
    }

    // Prepare the tree
    _initialSelection.indexSf2 = indexSf2;
    TreeModel * model = dynamic_cast<TreeModel*>(SoundfontManager::getInstance()->getModel(indexSf2));
    new TreeSortFilterProxy(indexSf2, ui->treeView, model, _initialSelection);
    connect(model, SIGNAL(saveExpandedState()), ui->treeView, SLOT(saveExpandedState()));
    connect(model, SIGNAL(restoreExpandedState()), ui->treeView, SLOT(restoreExpandedState()));

    // Prepare the actions
    ui->toolBar->setSf2Index(indexSf2);
}

void Editor::tabUpdate(QString editingSource)
{
    // State of the toolbar
    ui->toolBar->updateActions();

    // Update the current page
    if (ui->stackedMain->currentIndex() > 2)
    {
        Page * currentPage = dynamic_cast<Page *>(ui->stackedMain->currentWidget());
        currentPage->preparePage(editingSource);
    }

    // Update the footer
    if (!editingSource.startsWith("footer") && ui->stackedFooter->currentIndex() > 0)
    {
        AbstractFooter * absFooter = dynamic_cast<AbstractFooter *>(ui->stackedFooter->currentWidget());
        absFooter->updateInterface();
    }
}

void Editor::selectElement(EltID id)
{
    ui->treeView->onSelectionChanged(id);
}

void Editor::onSelectionChanged(IdList ids)
{
    _currentIds = ids;

    // Sample play is muted
    ContextManager::audio()->getSynth()->play(EltID(), -1, -1, 0);

    // Update the solo status
    SoundfontManager::getInstance()->solo()->selectionChanged(ids);

    // View and footer to display
    Page * currentPage = nullptr;
    QWidget * footer = nullptr;
    if (ids.empty())
        _currentElementType = elementUnknown;
    else
    {
        _currentElementType = ids[0].typeElement;
        currentPage = _pageSelector->getLastPage(_currentElementType);
        switch (ids[0].typeElement)
        {
        case elementSf2:
            footer = ui->footerSf2;
            break;
        case elementRootSmpl: case elementRootInst: case elementRootPrst:
            footer = ui->footerOverview;
            break;
        case elementSmpl: case elementInst: case elementInstSmpl:
            footer = ui->footerLinkedTo;
            break;
        case elementPrst: case elementPrstInst:
            footer = ui->footerPrst;
            break;
        default:
            break;
        }
    }

    // Display the view corresponding to the element type
    if (currentPage == nullptr)
    {
        ui->toolBar->clearDisplayOptions();
        ui->stackedMain->setCurrentWidget(ui->pageLogo);
    }
    else
    {
        if ((void *)currentPage == (void *)ui->stackedMain->currentWidget())
            currentPage->preparePage("command:selection", ids);
        else
            currentPage->preparePage("command:display", ids);
        ui->toolBar->setDisplayOptions(_pageSelector->getPages(_currentElementType), currentPage);

        // Display the page
        ui->stackedMain->setCurrentWidget(currentPage);
    }

    // Display the footer corresponding to the element type
    if (footer == nullptr)
        ui->stackedFooter->setCurrentWidget(ui->footerDefault);
    else
    {
        AbstractFooter * absFooter = dynamic_cast<AbstractFooter *>(footer);
        absFooter->setCurrentIds(ids);
        absFooter->updateInterface();
        ui->stackedFooter->setCurrentWidget(footer);
    }

    // Update the keyboard
    this->customizeKeyboard();
    scheduleKeyboardDisplayUpdate();
}

void Editor::displayOptionChanged(int displayOption)
{
    // Get the page to display
    QList<Page *> possiblePages = _pageSelector->getPages(_currentElementType);
    if (displayOption >= possiblePages.count())
        ui->stackedMain->setCurrentWidget(ui->pageLogo);
    else
    {
        Page * pageToDisplay = possiblePages[displayOption];
        if ((void *)pageToDisplay != (void *)ui->stackedMain->currentWidget())
        {
            pageToDisplay->preparePage("command:display", _currentIds);
            _pageSelector->setLastPage(_currentElementType, pageToDisplay);
            ui->stackedMain->setCurrentWidget(pageToDisplay);
        }
    }

    // Customize the keyboard
    this->customizeKeyboard();
}

void Editor::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    customizeKeyboard();
    scheduleKeyboardDisplayUpdate();

    if (_firstShow)
    {
        _firstShow = false;
        ui->treeView->setFocus();
    }
}

void Editor::onEditingDone(QString editingSource, QList<int> sf2Indexes)
{
    if (editingSource == "command:undo" || editingSource == "command:redo")
        customizeKeyboard();

    // Names, numbers or order of the elements possibly changed
    if (sf2Indexes.contains(this->getSf2Index()))
        scheduleKeyboardDisplayUpdate();
}

void Editor::customizeKeyboard()
{
    // This editor may not be the one that is displayed
    if (!this->isVisible())
        return;

    customizeKeyboard(_dialogKeyboard->getKeyboard(), _currentIds);
}

void Editor::customizeKeyboard(PianoKeybdCustom * keyboard, IdList currentIds)
{
    keyboard->clearCustomization();
    if (currentIds.isEmpty())
        return;

    // Browse all ids
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    IdList ids  = currentIds;
    RangesType defaultKeyRange;
    defaultKeyRange.byLo = 0;
    defaultKeyRange.byHi = 127;
    bool defaultDefined = false;
    bool displayRootKeys = true;
    for (int i = 0; i < currentIds.count(); i++)
    {
        EltID id = currentIds[i];

        // Nothing to customize for headers
        if (id.typeElement == elementSf2 || id.typeElement == elementRootSmpl ||
            id.typeElement == elementRootInst || id.typeElement == elementRootPrst)
            return;

        if (id.typeElement == elementSmpl)
        {
            // Gather all sample root keys
            QList<int> rootKeys;
            bool uniqueSample = true;
            rootKeys << sf2->get(id, champ_byOriginalPitch).bValue;
            for (int j = i + 1; j < currentIds.count(); j++)
            {
                if (currentIds[j].typeElement == elementSmpl)
                {
                    uniqueSample = false;
                    int rootKey = sf2->get(currentIds[j], champ_byOriginalPitch).bValue;
                    if (!rootKeys.contains(rootKey))
                        rootKeys << rootKey;
                }
            }

            // Show the rootkeys and enable the piano if there is only one sample
            foreach (int rootKey, rootKeys)
                keyboard->addRangeAndRootKey(rootKey, uniqueSample ? 0 : -1, uniqueSample ? 127 : -1);
            return;
        }

        if (id.typeElement == elementInst || id.typeElement == elementPrst)
        {
            // If more than one global divison are in the list, don't customize
            for (int j = i + 1; j < currentIds.count(); j++)
                if (currentIds[j].typeElement == elementInst || currentIds[j].typeElement == elementPrst)
                    return;

            // Default key range of the divisions
            if (sf2->isSet(id, champ_keyRange))
            {
                defaultKeyRange = sf2->get(id, champ_keyRange).rValue;
                defaultDefined = true;
            }

            // Only one instrument or preset: all related divisions are selected
            ids.clear();
            id.typeElement = id.typeElement == elementInst ? elementInstSmpl : elementPrstInst;
            foreach (int j, sf2->getSiblings(id))
            {
                id.indexElt2 = j;
                ids << id;
            }

            // No root keys
            displayRootKeys = false;
            break;
        }

        // Default key range
        if (!defaultDefined)
        {
            if (id.typeElement == elementInstSmpl)
                id.typeElement = elementInst;
            else
                id.typeElement = elementPrst;
            if (sf2->isSet(id, champ_keyRange))
                defaultKeyRange = sf2->get(id, champ_keyRange).rValue;
            defaultDefined = true;
        }

        // No root keys if a division of a preset is selected
        if (id.typeElement == elementPrstInst)
            displayRootKeys = false;
    }

    // Display the divisions
    int rootKey = -1;
    QMap<int, QVector<bool> > rangeByInst;
    foreach (EltID id, ids)
    {
        if (id.typeElement == elementInstSmpl)
        {
            // Corresponding root key, if needed
            if (displayRootKeys)
            {
                if (sf2->isSet(id, champ_overridingRootKey))
                    rootKey = sf2->get(id, champ_overridingRootKey).wValue;
                else
                {
                    EltID idSmpl(elementSmpl, id.indexSf2, sf2->get(id, champ_sampleID).dwValue);
                    rootKey = sf2->get(idSmpl, champ_byOriginalPitch).bValue;
                }
            }

            // Add the segment to the keyboard
            RangesType keyRange = defaultKeyRange;
            if (sf2->isSet(id, champ_keyRange))
                keyRange = sf2->get(id, champ_keyRange).rValue;
            keyboard->addRangeAndRootKey(rootKey, keyRange.byLo, keyRange.byHi);
        }
        else // elementPrstInst
        {
            // Maximum key range of this division
            RangesType maxRange = defaultKeyRange;
            if (sf2->isSet(id, champ_keyRange))
                maxRange = sf2->get(id, champ_keyRange).rValue;

            // Instrument target by this division
            int instId = sf2->get(id, champ_instrument).dwValue;
            if (!rangeByInst.contains(instId))
                rangeByInst[instId] = getEnabledKeysForInstrument(EltID(elementInst, id.indexSf2, instId));

            // Find the instrument ranges within the max range
            int startKey = -1;
            for (int key = maxRange.byLo; key <= maxRange.byHi; key++)
            {
                if (rangeByInst[instId][key])
                {
                    // Possibly start a range
                    if (startKey == -1)
                        startKey = key;
                }
                else
                {
                    if (startKey != -1)
                    {
                        // Close a range
                        keyboard->addRangeAndRootKey(-1, startKey, key - 1);
                        startKey = -1;
                    }
                }
            }

            // Final range
            if (startKey != -1)
                keyboard->addRangeAndRootKey(-1, startKey, maxRange.byHi);
        }
    }
}

QVector<bool> Editor::getEnabledKeysForInstrument(EltID idInst)
{
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    QVector<bool> result(128);
    result.fill(false);

    // Default range of this instrument
    RangesType defInstRange;
    if (sf2->isSet(idInst, champ_keyRange))
        defInstRange = sf2->get(idInst, champ_keyRange).rValue;
    else
    {
        defInstRange.byLo = 0;
        defInstRange.byHi = 127;
    }

    // Browse all divisions inside the instrument
    EltID idInstSmpl(elementInstSmpl, idInst.indexSf2, idInst.indexElt);
    foreach (int j, sf2->getSiblings(idInstSmpl))
    {
        idInstSmpl.indexElt2 = j;
        RangesType instDivRange = defInstRange;
        if (sf2->isSet(idInstSmpl, champ_keyRange))
            instDivRange = sf2->get(idInstSmpl, champ_keyRange).rValue;

        // And set all used keys to "true"
        for (unsigned int key = instDivRange.byLo; key <= instDivRange.byHi; key++)
            result[key] = true;
    }

    return result;
}

void Editor::onErrorEncountered(QString text)
{
    QMessageBox::warning(this, tr("Warning"), text);
}

void Editor::onRootKeyChanged(int rootKey)
{
    _dialogKeyboard->getKeyboard()->clearCustomization();
    _dialogKeyboard->getKeyboard()->addRangeAndRootKey(rootKey, 0, 127);
}

void Editor::onPageHidden()
{
    ContextManager::audio()->getSynth()->play(EltID(), -1, -1, 0);
    _dialogKeyboard->getKeyboard()->clearCustomization();
}

bool Editor::processKey(int channel, int key, int vel)
{
    if (channel != -1)
        return false;

    // This editor may not be the one that is displayed
    if (!this->isVisible())
        return false;

    // GUI thread
    processKeyMainThread(channel, key, vel);

    // SAMPLE

    IdList ids = _currentIds.getSelectedIds(elementSmpl);
    if (ids.count() == 1)
        ContextManager::audio()->getSynth()->play(ids[0], -1, key, vel);

    // INSTRUMENT

    ids = _currentIds.getSelectedIds(elementInst);
    if (ids.count() == 1)
    {
        if (vel > 0)
            ContextManager::audio()->getSynth()->play(ids[0], -1, key, vel);
        else
            ContextManager::audio()->getSynth()->play(EltID(elementSf2, ids[0].indexSf2), -1, key, 0);
    }

    // PRESET
    ids = _currentIds.getSelectedIds(elementPrst);
    if (ids.count() == 1)
    {
        if (vel > 0)
            ContextManager::audio()->getSynth()->play(ids[0], -1, key, vel);
        else
            ContextManager::audio()->getSynth()->play(EltID(elementSf2, ids[0].indexSf2), -1, key, 0);
    }

    return false;
}

void Editor::onProcessKeyMainThread(int channel, int key, int vel)
{
    Q_UNUSED(channel)

    // Inner page
    Page * page = _pageSelector->getLastPage(_currentElementType);
    if (page != nullptr)
        page->onKeyPlayed(key, vel);

    // INSTRUMENT

    IdList ids = _currentIds.getSelectedIds(elementInst);
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    if (ids.count() == 1)
    {
        if (vel > 0)
        {
            // Emphasize the related ranges
            IdList currentIds = showPlayedRanges(_dialogKeyboard->getKeyboard(), ids[0], key, vel);

            // Possibly update the current selection
            if (!currentIds.isEmpty() && (QApplication::queryKeyboardModifiers() & Qt::ControlModifier) != 0)
                ui->treeView->onSelectionChanged(currentIds);
        }
        else
            _dialogKeyboard->getKeyboard()->removeCurrentRange(key);
    }

    // PRESET

    ids = _currentIds.getSelectedIds(elementPrst);
    if (ids.count() == 1)
    {
        // Possibly update the current selection
        if (vel > 0 && (QApplication::queryKeyboardModifiers() & Qt::ControlModifier) != 0)
        {
            EltID idPrst = ids[0];
            idPrst.typeElement = elementPrst;
            RangesType defaultKeyRange, defaultVelRange;
            if (sf2->isSet(idPrst, champ_keyRange))
                defaultKeyRange = sf2->get(idPrst, champ_keyRange).rValue;
            else
            {
                defaultKeyRange.byLo = 0;
                defaultKeyRange.byHi = 127;
            }
            if (sf2->isSet(idPrst, champ_velRange))
                defaultVelRange = sf2->get(idPrst, champ_velRange).rValue;
            else
            {
                defaultVelRange.byLo = 0;
                defaultVelRange.byHi = 127;
            }

            EltID idPrstInst = ids[0];
            idPrstInst.typeElement = elementPrstInst;
            IdList currentIds;
            foreach (int i, sf2->getSiblings(idPrstInst))
            {
                idPrstInst.indexElt2 = i;
                int keyMin, keyMax, velMin, velMax;
                if (sf2->isSet(idPrstInst, champ_keyRange))
                {
                    RangesType rangeTmp = sf2->get(idPrstInst, champ_keyRange).rValue;
                    keyMin = rangeTmp.byLo;
                    keyMax = rangeTmp.byHi;
                }
                else
                {
                    keyMin = defaultKeyRange.byLo;
                    keyMax = defaultKeyRange.byHi;
                }
                if (sf2->isSet(idPrstInst, champ_velRange))
                {
                    RangesType rangeTmp = sf2->get(idPrstInst, champ_velRange).rValue;
                    velMin = rangeTmp.byLo;
                    velMax = rangeTmp.byHi;
                }
                else
                {
                    velMin = defaultVelRange.byLo;
                    velMax = defaultVelRange.byHi;
                }
                if (keyMin <= key && keyMax >= key && velMin <= vel && velMax >= vel)
                    currentIds << idPrstInst;
            }

            if (!currentIds.isEmpty())
                ui->treeView->onSelectionChanged(currentIds);
        }
    }
}

IdList Editor::showPlayedRanges(PianoKeybdCustom * keyboard, EltID idInst, int key, int vel)
{
    SoundfontManager * sf2 = SoundfontManager::getInstance();
    idInst.typeElement = elementInst;
    RangesType defaultKeyRange, defaultVelRange;
    if (sf2->isSet(idInst, champ_keyRange))
        defaultKeyRange = sf2->get(idInst, champ_keyRange).rValue;
    else
    {
        defaultKeyRange.byLo = 0;
        defaultKeyRange.byHi = 127;
    }
    if (sf2->isSet(idInst, champ_velRange))
        defaultVelRange = sf2->get(idInst, champ_velRange).rValue;
    else
    {
        defaultVelRange.byLo = 0;
        defaultVelRange.byHi = 127;
    }

    EltID idInstSmpl = idInst;
    idInstSmpl.typeElement = elementInstSmpl;
    IdList currentIds;
    foreach (int i, sf2->getSiblings(idInstSmpl))
    {
        idInstSmpl.indexElt2 = i;
        int keyMin, keyMax, velMin, velMax;
        if (sf2->isSet(idInstSmpl, champ_keyRange))
        {
            RangesType rangeTmp = sf2->get(idInstSmpl, champ_keyRange).rValue;
            keyMin = rangeTmp.byLo;
            keyMax = rangeTmp.byHi;
        }
        else
        {
            keyMin = defaultKeyRange.byLo;
            keyMax = defaultKeyRange.byHi;
        }
        if (sf2->isSet(idInstSmpl, champ_velRange))
        {
            RangesType rangeTmp = sf2->get(idInstSmpl, champ_velRange).rValue;
            velMin = rangeTmp.byLo;
            velMax = rangeTmp.byHi;
        }
        else
        {
            velMin = defaultVelRange.byLo;
            velMax = defaultVelRange.byHi;
        }
        if (keyMin <= key && keyMax >= key && velMin <= vel && velMax >= vel)
        {
            currentIds << idInstSmpl;
            keyboard->addCurrentRange(key, keyMin, keyMax);
        }
    }

    return currentIds;
}

void Editor::onActionRequired(TabAction action)
{
    switch (action)
    {
    case Tab::SEARCH:
        ui->editFilter->selectAll();
        ui->editFilter->setFocus();
        _searchAnimation->stop();
        _searchAnimation->start();
        break;
    case Tab::UNDO:
        SoundfontManager::getInstance()->undo(this->getSf2Index());
        break;
    case Tab::REDO:
        SoundfontManager::getInstance()->redo(this->getSf2Index());
        break;
    case Tab::PREVIOUS_ELEMENT: case Tab::NEXT_ELEMENT: {
        // The selection of the tree changes, the focus staying where it is (virtual keyboard)
        EltID id = getNavigationTarget(action == Tab::NEXT_ELEMENT ? 1 : -1);
        if (id.typeElement != elementUnknown)
            ui->treeView->onSelectionChanged(IdList(id));
    } break;
    case Tab::PREVIOUS_FILE: case Tab::NEXT_FILE: {
        // Editor before or after this one in the order of the tabs, with its own selection
        TabManager * tabManager = TabManager::getInstance();
        Editor * editor = tabManager != nullptr ? tabManager->getNeighborEditor(this, action == Tab::NEXT_FILE ? 1 : -1) : nullptr;
        if (editor != nullptr)
            tabManager->setCurrentWidget(editor);
    } break;
    default:
        break;
    }
}

EltID Editor::getPlayedElement()
{
    // Same rule as processKey()
    QList<ElementType> types;
    types << elementSmpl << elementInst << elementPrst;
    foreach (ElementType type, types)
    {
        IdList ids = _currentIds.getSelectedIds(type);
        if (ids.count() == 1)
            return ids[0];
    }
    return EltID(elementUnknown);
}

EltID Editor::getNavigationTarget(int direction)
{
    if (this->getSf2Index() == -1 || _currentIds.isEmpty())
        return EltID(elementUnknown);

    // Element before or after the element played, in the order of the tree
    EltID id = getPlayedElement();
    if (id.typeElement != elementUnknown)
        return ui->treeView->getNeighbor(id, direction);

    // Otherwise the next element is the first one of the category selected
    if (direction < 0)
        return EltID(elementUnknown);
    switch (_currentIds[0].typeElement)
    {
    case elementRootSmpl:
        return ui->treeView->getFirstElement(elementSmpl);
    case elementRootInst:
        return ui->treeView->getFirstElement(elementInst);
    case elementRootPrst:
        return ui->treeView->getFirstElement(elementPrst);
    case elementSf2:
        id = ui->treeView->getFirstElement(elementPrst);
        if (id.typeElement == elementUnknown)
            id = ui->treeView->getFirstElement(elementInst);
        if (id.typeElement == elementUnknown)
            id = ui->treeView->getFirstElement(elementSmpl);
        return id;
    default:
        // Several elements selected
        return EltID(elementUnknown);
    }
}

KeyboardDisplayContent Editor::getKeyboardDisplayContent()
{
    KeyboardDisplayContent content;
    SoundfontManager * sm = SoundfontManager::getInstance();
    int sf2Index = this->getSf2Index();

    // File, or name of the soundfont if it has never been saved
    QString filePath = this->getFilePath();
    if (!filePath.isEmpty())
        content.fileName = QFileInfo(filePath).fileName();
    else if (sf2Index != -1)
    {
        content.fileName = sm->getQstr(EltID(elementSf2, sf2Index), champ_name);
        if (content.fileName.isEmpty())
            content.fileName = QCoreApplication::translate("SoundfontTab", "Untitled");
    }

    // Element played
    EltID id = getPlayedElement();
    if (id.typeElement != elementUnknown)
    {
        content.elementType = id.typeElement;
        content.elementName = sm->getQstr(id, champ_name);
        if (id.typeElement == elementPrst)
            content.elementNumber = QString("%1:%2")
                                        .arg(Utils::bankToString(sm->get(id, champ_wBank).wValue, 3, sm->isBankLsbUsed(id)))
                                        .arg(sm->get(id, champ_wPreset).wValue, 3, 10, QChar('0'));
    }

    // Navigation among the elements, and among the editors in the order of the tabs
    content.hasPreviousElement = getNavigationTarget(-1).typeElement != elementUnknown;
    content.hasNextElement = getNavigationTarget(1).typeElement != elementUnknown;
    TabManager * tabManager = TabManager::getInstance();
    content.hasPreviousFile = tabManager != nullptr && tabManager->getNeighborEditor(this, -1) != nullptr;
    content.hasNextFile = tabManager != nullptr && tabManager->getNeighborEditor(this, 1) != nullptr;

    return content;
}

void Editor::applyFilter()
{
    _filterTimer.stop(); // When called before the end of the delay
    TreeSortFilterProxy * proxy = dynamic_cast<TreeSortFilterProxy *>(ui->treeView->model());
    if (proxy != nullptr)
        proxy->filterChanged(ui->editFilter->text());

    // The navigation among the elements depends on the filter
    scheduleKeyboardDisplayUpdate();
}

void Editor::scheduleKeyboardDisplayUpdate()
{
    if (_keyboardDisplayUpdateScheduled)
        return;
    _keyboardDisplayUpdateScheduled = true;
    QMetaObject::invokeMethod(this, [this]() {
        _keyboardDisplayUpdateScheduled = false;
        updateKeyboardDisplay();
    }, Qt::QueuedConnection);
}

void Editor::updateKeyboardDisplay()
{
    // This editor may not be the one that is displayed
    if (_dialogKeyboard != nullptr && this->isVisible())
        _dialogKeyboard->setDisplayContent(getKeyboardDisplayContent());
}

bool Editor::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->editFilter && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Up)
        {
            // The filter typed must be applied first
            if (_filterTimer.isActive())
                applyFilter();

            // Select the first element in the list (if any)
            if (ui->treeView->model() && ui->treeView->model()->rowCount() >= 4)
            {
                QModelIndex indexRootPrst = ui->treeView->model()->index(3, 0);
                if (ui->treeView->model()->rowCount(indexRootPrst) > 0)
                {
                    ui->treeView->setFocus();
                    ui->treeView->setCurrentIndex(ui->treeView->model()->index(ui->treeView->model()->rowCount(indexRootPrst) - 1, 0, indexRootPrst));
                }
            }
            return true;
        }
    }
    else if (obj == ui->editFilter && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut))
    {
        // The placeholder color depends on the focus
        updateSearchStyle(ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT));
    }

    return Tab::eventFilter(obj, event);
}

void Editor::onSearchAnimationValueChanged(const QVariant &value)
{
    updateSearchStyle(value.value<QColor>());
}

void Editor::updateSearchStyle(QColor focusBackgroundColor)
{
    QString highlightColorBackground = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_BACKGROUND).name();
    QString highlightColorText = ContextManager::theme()->getColor(ThemeManager::HIGHLIGHTED_TEXT).name();

    // Qt ignores the placeholder color in ":focus", the color is thus set in the main rule according to the focus
    QColor placeholderColor = ContextManager::theme()->getColor(ui->editFilter->hasFocus() ?
                                                                    ThemeManager::HIGHLIGHTED_BACKGROUND : ThemeManager::HIGHLIGHTED_TEXT);
    placeholderColor.setAlpha(128);

    // Merged with the bar when not focused, inverted colors and set in the bar otherwise
    // (padding compensated by the margin so that the text doesn't move)
    ui->editFilter->setStyleSheet("QLineEdit{background-color:" + highlightColorBackground +
                                  ";color:" + highlightColorText +
                                  ";selection-background-color:" + highlightColorText +
                                  ";selection-color:" + highlightColorBackground +
#if QT_VERSION >= 0x060500
                                  ";placeholder-text-color:" + placeholderColor.name(QColor::HexArgb) +
#endif
                                  ";border:0;padding-left:4px}" +
                                  "QLineEdit:focus{background-color:" + focusBackgroundColor.name() +
                                  ";color:" + highlightColorBackground +
                                  ";selection-background-color:" + highlightColorBackground +
                                  ";selection-color:" + highlightColorText +
                                  ";margin:2px;padding-left:2px;border-radius:2px}");

#if QT_VERSION < 0x060500
    // Property "placeholder-text-color" not available before Qt 6.5, the palette is used instead
    // (set after the style sheet since applying a style sheet restores the previous palette)
    QPalette palette = ui->editFilter->palette();
    palette.setColor(QPalette::PlaceholderText, placeholderColor);
    ui->editFilter->setPalette(palette);
#endif
}