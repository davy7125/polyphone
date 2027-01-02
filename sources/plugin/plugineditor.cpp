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


#include "plugineditor.h"
#include <iterator>
#include "plugintemperamentkeyboard.h"
#include "BinaryData.h"

// Colors of the theme "Dark, orange" of the editor
static const juce::Colour WINDOW_COLOR(0xff323232);
static const juce::Colour HEADER_COLOR(0xff282828);
static const juce::Colour BUTTON_COLOR(0xff494949);
static const juce::Colour LIST_COLOR(0xff191919);
static const juce::Colour ALTERNATIVE_COLOR(0xff222222);
static const juce::Colour OUTLINE_COLOR(0xff5a5a5a);
static const juce::Colour TEXT_COLOR(0xffe6e6e6);
static const juce::Colour DIM_TEXT_COLOR(0xff9a9a9a);
static const juce::Colour HIGHLIGHT_COLOR(0xffff8234);
static const juce::Colour HIGHLIGHTED_TEXT_COLOR(0xff000000);
static const juce::Colour ERROR_COLOR(0xffff5050);

static const int POLYPHONIES[] = { 64, 128, 256, 512, 1024, 2048, 4096 };

// Size of the window: its height follows the groups on the right side (the room left going to the note and the
// velocity, both as high as the rows of the note by default); its width is the one needed by these groups, the room
// left going to the presets
static const int PRESETS_DEFAULT_WIDTH = 290;
static const int PRESETS_MINIMUM_WIDTH = 240;
static const int MAXIMUM_WIDTH = 1800;
static const int MAXIMUM_HEIGHT = 1400;
static const int FIXED_HEIGHT = 60 + 36 + 90 + 16; // Header, footer, keyboard, margins of the body

// Groups: margin and title (with a switch on its right side for the groups that can be collapsed, their content being
// a bit lower), then their content: rows of the note, temperaments (2 rows on the left, the 12 notes on the right),
// knobs of an effect
static const int GROUP_TITLE_HEIGHT = 18;
static const int COLLAPSED_GROUP_HEIGHT = 4 + GROUP_TITLE_HEIGHT + 4;
static const int CONTENT_MARGIN = 6;
static const int GROUP_SPACING = 8;
static const int TUNING_ROW_HEIGHT = 24;
static const int TUNING_ROW_SPACING = 4;
static const int TOP_ROW_HEIGHT = 114; // Note (3 rows) and velocity, at least
static const int GLIDE_BAR_MARGIN = 30; // Around its text, at least
static const int TEMPERAMENT_KEYBOARD_HEIGHT = 2 * TUNING_ROW_HEIGHT + TUNING_ROW_SPACING;
static const int TEMPERAMENTS_CONTENT_HEIGHT = CONTENT_MARGIN + TEMPERAMENT_KEYBOARD_HEIGHT + 4;
static const int KNOBS_HEIGHT = 90;
static const int KNOB_WIDTH = 64; // Same width for all the knobs of the effects
static const int EFFECT_CONTENT_HEIGHT = CONTENT_MARGIN + KNOBS_HEIGHT;
static const float TOGGLE_FONT_SIZE = 14.0f;

// Parameters of the switches of the groups (PluginEditor::SwitchedGroup)
static const char * const SWITCH_IDS[] = { "temperamentEnabled", "envelopeEnabled", "reverbEnabled", "chorusEnabled" };

// Knobs after the gain (PluginEditor::_knobs): reverb, chorus, envelope with the relative mode (attack, decay, sustain,
// release) then with the fixed mode (same order)
static const size_t FIRST_CHORUS_KNOB = 5;
static const size_t FIRST_ENVELOPE_KNOB = 8;
static const char * const ENVELOPE_PARAMETER_IDS[] = { "attackFactor", "decayFactor", "sustainOffset", "releaseFactor",
                                                      "attackTime", "decayTime", "sustainLevel", "releaseTime" };

// Identifiers of the items of the settings menu
static const int MENU_CHANNEL = 10000; // + channel
static const int MENU_STORE_SOUNDFONT = 20000;
static const int MENU_MULTIPLE_OUTPUTS = 20001;
static const int MENU_FIXED_LATENCY = 20002;
static const int MENU_CLIPPING = 20003;
static const int MENU_SYSTEM_LANGUAGE = 30000;
static const int MENU_LANGUAGE = 30001; // + index of the language

// Errors given by the synth core (SynthSoundfontFile, Sf2Reader) and by the processor, translated when they are shown.
// The other ones are "cannot open the file <path>" and "invalid <chunk> index" (see translateError).
static const char * const ERRORS[] = {
    QT_TRANSLATE_NOOP("PluginEditor", "cannot open the file"),
    QT_TRANSLATE_NOOP("PluginEditor", "file recursion (#include)"),
    QT_TRANSLATE_NOOP("PluginEditor", "not enough memory"),
    QT_TRANSLATE_NOOP("PluginEditor", "this is not a DLS file"),
    QT_TRANSLATE_NOOP("PluginEditor", "invalid header"),
    QT_TRANSLATE_NOOP("PluginEditor", "corrupted file (sdta)"),
    QT_TRANSLATE_NOOP("PluginEditor", "corrupted file (pdta)"),
    QT_TRANSLATE_NOOP("PluginEditor", "SFe files require Polyphone 3.0 or later")
};

// Tooltip of a slider, also given to its text box and its buttons (JUCE gives it to them only when they are created,
// the text box covering the whole bar of a BarSlider)
static void setSliderTooltip(juce::Slider &slider, const juce::String &tooltip)
{
    slider.setTooltip(tooltip);
    for (juce::Component * child : slider.getChildren())
        if (juce::SettableTooltipClient * client = dynamic_cast<juce::SettableTooltipClient *>(child))
            client->setTooltip(tooltip);
}

// Beginning of the current value in a tooltip, after the help: drawn in bold (invisible character, a word joiner)
static const juce::juce_wchar TOOLTIP_VALUE_MARK = 0x2060;

// Titles of the groups
static juce::Font getTitleFont()
{
    return juce::Font(juce::FontOptions(13.0f, juce::Font::bold));
}

static int getLabelWidth(const juce::Label &label)
{
    return juce::GlyphArrangement::getStringWidthInt(label.getFont(), label.getText()) + 10;
}

static bool isSoundfontFile(const juce::String &path)
{
    return path.endsWithIgnoreCase(".sf2") || path.endsWithIgnoreCase(".sf3") || path.endsWithIgnoreCase(".sfz") ||
           path.endsWithIgnoreCase(".dls");
}

/// Look and feel

// Text of a preset with a bank LSB: "000.066:005 name"
static bool isPresetWithLsb(const juce::String &text)
{
    return text.length() >= 11 && text[3] == '.' && text[7] == ':' &&
           (text.substring(0, 3) + text.substring(4, 7) + text.substring(8, 11)).containsOnly("0123456789");
}

// Draw such a text, the LSB being a small bold superscript without the dot, as in the editor
static void drawPresetWithLsb(juce::Graphics &g, const juce::String &text, const juce::Font &font,
                              juce::Rectangle<int> area, float minimumHorizontalScale)
{
    // The top of the small digits is aligned with the top of the others
    juce::Font smallFont = font.boldened().withHeight(0.65f * font.getHeight());
    auto getDigitHeight = [](const juce::Font &digitFont) {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText(digitFont, "0", 0.0f, 0.0f);
        juce::Path path;
        glyphs.createPath(path);
        return path.getBounds().getHeight();
    };
    float x = static_cast<float>(area.getX());
    float y = static_cast<float>(area.getY()) + 0.5f * (static_cast<float>(area.getHeight()) - font.getHeight()) +
              font.getAscent();
    juce::GlyphArrangement numbers;
    numbers.addLineOfText(font, text.substring(0, 3), x, y);
    x += juce::GlyphArrangement::getStringWidth(font, text.substring(0, 3)) + 1.0f;
    numbers.addLineOfText(smallFont, text.substring(4, 7), x, y - getDigitHeight(font) + getDigitHeight(smallFont));
    x += juce::GlyphArrangement::getStringWidth(smallFont, text.substring(4, 7)) + 1.0f;
    numbers.draw(g);

    g.setFont(font);
    g.drawFittedText(text.substring(7), area.withLeft(juce::jmin(area.getRight(), juce::roundToInt(x))),
                     juce::Justification::centredLeft, 1, minimumHorizontalScale);
}

class PluginEditor::LookAndFeel: public juce::LookAndFeel_V4
{
public:
    LookAndFeel() :
        juce::LookAndFeel_V4(juce::LookAndFeel_V4::ColourScheme(WINDOW_COLOR, BUTTON_COLOR, HEADER_COLOR, OUTLINE_COLOR,
                                                                 TEXT_COLOR, HIGHLIGHT_COLOR, HIGHLIGHTED_TEXT_COLOR,
                                                                 HIGHLIGHT_COLOR, TEXT_COLOR))
    {
        setColour(juce::Slider::rotarySliderFillColourId, HIGHLIGHT_COLOR);
        setColour(juce::Slider::rotarySliderOutlineColourId, LIST_COLOR);
        setColour(juce::Slider::thumbColourId, TEXT_COLOR);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ListBox::backgroundColourId, LIST_COLOR);
        setColour(juce::ListBox::outlineColourId, OUTLINE_COLOR);
        setColour(juce::TextButton::buttonColourId, BUTTON_COLOR);
        setColour(juce::TextButton::buttonOnColourId, HIGHLIGHT_COLOR);
        setColour(juce::TextButton::textColourOnId, HIGHLIGHTED_TEXT_COLOR);
        setColour(juce::ComboBox::backgroundColourId, BUTTON_COLOR);
        setColour(juce::ComboBox::outlineColourId, OUTLINE_COLOR);
        setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, HIGHLIGHT_COLOR);
        setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, HIGHLIGHT_COLOR.withAlpha(0.3f));
        setColour(juce::ScrollBar::thumbColourId, OUTLINE_COLOR);
    }

    // Box on the right side of the text, the text being aligned on the right (option of the temperaments, on the right
    // side of its row)
    void drawToggleButton(juce::Graphics &g, juce::ToggleButton &button, bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override
    {
        float tickWidth = 1.1f * TOGGLE_FONT_SIZE;
        drawTickBox(g, button, static_cast<float>(button.getWidth()) - tickWidth - 4.0f,
                    (static_cast<float>(button.getHeight()) - tickWidth) * 0.5f, tickWidth, tickWidth,
                    button.getToggleState(), button.isEnabled(), shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        g.setColour(button.findColour(juce::ToggleButton::textColourId));
        g.setFont(juce::FontOptions(TOGGLE_FONT_SIZE));
        if (!button.isEnabled())
            g.setOpacity(0.5f);
        g.drawFittedText(button.getButtonText(),
                         button.getLocalBounds().withTrimmedRight(juce::roundToInt(tickWidth) + 10).withTrimmedLeft(2),
                         juce::Justification::centredRight, 1);
    }

    // Knob whose value arc starts from a neutral value: the gain (property "bipolar", 0 dB in the middle, toward the left
    // for an attenuation and toward the right for an amplification), larger in its room (header) with a smaller thumb,
    // or the knobs of the relative envelope (property "neutral": its value, the soundfont being followed). Otherwise as
    // LookAndFeel_V4.
    void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height, float sliderPos,
                          const float rotaryStartAngle, const float rotaryEndAngle, juce::Slider &slider) override
    {
        bool isGain = static_cast<bool>(slider.getProperties()["bipolar"]);
        const juce::var &neutral = slider.getProperties()["neutral"];
        if (!isGain && neutral.isVoid())
        {
            juce::LookAndFeel_V4::drawRotarySlider(g, x, y, width, height, sliderPos, rotaryStartAngle, rotaryEndAngle,
                                                   slider);
            return;
        }

        juce::Rectangle<float> bounds = juce::Rectangle<int>(x, y, width, height).toFloat()
                                            .reduced(isGain ? 3.0f : 10.0f);
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        double neutralValue = isGain ? 0.0 : static_cast<double>(neutral);
        float middleAngle = rotaryStartAngle + static_cast<float>(slider.valueToProportionOfLength(neutralValue)) *
                                                   (rotaryEndAngle - rotaryStartAngle);
        float lineWidth = juce::jmin(8.0f, radius * 0.5f);
        float arcRadius = radius - lineWidth * 0.5f;
        juce::PathStrokeType stroke(lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path backgroundArc;
        backgroundArc.addCentredArc(bounds.getCentreX(), bounds.getCentreY(), arcRadius, arcRadius, 0.0f,
                                    rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(slider.findColour(juce::Slider::rotarySliderOutlineColourId));
        g.strokePath(backgroundArc, stroke);
        if (slider.isEnabled() && std::abs(toAngle - middleAngle) > 0.01f)
        {
            juce::Path valueArc;
            valueArc.addCentredArc(bounds.getCentreX(), bounds.getCentreY(), arcRadius, arcRadius, 0.0f,
                                   juce::jmin(middleAngle, toAngle), juce::jmax(middleAngle, toAngle), true);
            g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
            g.strokePath(valueArc, stroke);
        }

        juce::Point<float> thumbPoint(bounds.getCentreX() + arcRadius * std::cos(toAngle - juce::MathConstants<float>::halfPi),
                                      bounds.getCentreY() + arcRadius * std::sin(toAngle - juce::MathConstants<float>::halfPi));
        float thumbWidth = (isGain ? 1.4f : 2.0f) * lineWidth;
        g.setColour(slider.findColour(juce::Slider::thumbColourId));
        g.fillEllipse(juce::Rectangle<float>(thumbWidth, thumbWidth).withCentre(thumbPoint));
    }

    // Horizontal slider filled from a neutral value (property "neutral": the linear velocity curve in the middle) to its
    // value, otherwise as LookAndFeel_V4
    void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                          float maxSliderPos, const juce::Slider::SliderStyle style, juce::Slider &slider) override
    {
        const juce::var &neutral = slider.getProperties()["neutral"];
        if (neutral.isVoid() || style != juce::Slider::LinearHorizontal)
        {
            juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style,
                                                   slider);
            return;
        }

        // Track, filled part and thumb as LookAndFeel_V4
        float trackWidth = juce::jmin(6.0f, static_cast<float>(height) * 0.25f);
        float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        juce::PathStrokeType stroke(trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path track;
        track.startNewSubPath(static_cast<float>(x), centreY);
        track.lineTo(static_cast<float>(x + width), centreY);
        g.setColour(slider.findColour(juce::Slider::backgroundColourId));
        g.strokePath(track, stroke);
        float neutralPos = static_cast<float>(x) + static_cast<float>(width) *
                                                       static_cast<float>(slider.valueToProportionOfLength(neutral));
        if (slider.isEnabled() && std::abs(sliderPos - neutralPos) > 0.5f)
        {
            juce::Path filled;
            filled.startNewSubPath(neutralPos, centreY);
            filled.lineTo(sliderPos, centreY);
            g.setColour(slider.findColour(juce::Slider::trackColourId));
            g.strokePath(filled, stroke);
        }
        float thumbWidth = static_cast<float>(getSliderThumbRadius(slider));
        g.setColour(slider.findColour(juce::Slider::thumbColourId));
        g.fillEllipse(juce::Rectangle<float>(thumbWidth, thumbWidth).withCentre({ sliderPos, centreY }));
    }

    // Lists of the combo boxes shown inside the window of the plugin rather than in their own windows: a long list
    // (irregular temperaments, instruments of a large soundfont) is then scrolled and drawn by the window of the plugin,
    // whatever the host and the system (a separate window could not be scrolled with the wheel on Linux)
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox &box, juce::Label &label) override
    {
        return juce::LookAndFeel_V4::getOptionsForComboBoxPopupMenu(box, label)
            .withParentComponent(box.getTopLevelComponent());
    }

    // Bank LSB of a preset as a superscript in the combo boxes (items and current text) and the labels, otherwise as
    // LookAndFeel_V4 (same colors, font and position)
    void drawPopupMenuItem(juce::Graphics &g, const juce::Rectangle<int> &area, bool isSeparator, bool isActive,
                           bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String &text,
                           const juce::String &shortcutKeyText, const juce::Drawable * icon,
                           const juce::Colour * textColour) override
    {
        juce::Rectangle<int> textArea = area.reduced(1);
        textArea.reduce(juce::jmin(5, area.getWidth() / 20), 0);
        float maxFontHeight = static_cast<float>(textArea.getHeight()) / 1.3f;
        juce::Font font = getPopupMenuFont();
        if (font.getHeight() > maxFontHeight)
            font.setHeight(maxFontHeight);
        textArea.removeFromLeft(juce::roundToInt(maxFontHeight));
        textArea.removeFromRight(3);

        // Everything except the text, then the text
        bool hasLsb = !isSeparator && !hasSubMenu && icon == nullptr && isPresetWithLsb(text);
        juce::LookAndFeel_V4::drawPopupMenuItem(g, area, isSeparator, isActive, isHighlighted, isTicked, hasSubMenu,
                                                hasLsb ? juce::String() : text, shortcutKeyText, icon, textColour);
        if (!hasLsb)
            return;
        if (isHighlighted && isActive)
            g.setColour(findColour(juce::PopupMenu::highlightedTextColourId));
        else
            g.setColour((textColour == nullptr ? findColour(juce::PopupMenu::textColourId) : *textColour)
                            .withMultipliedAlpha(isActive ? 1.0f : 0.5f));
        drawPresetWithLsb(g, text, font, textArea, 0.0f);
    }

    void drawLabel(juce::Graphics &g, juce::Label &label) override
    {
        if (label.isBeingEdited() || !isPresetWithLsb(label.getText()))
        {
            juce::LookAndFeel_V4::drawLabel(g, label);
            return;
        }
        float alpha = label.isEnabled() ? 1.0f : 0.5f;
        g.fillAll(label.findColour(juce::Label::backgroundColourId));
        g.setColour(label.findColour(juce::Label::textColourId).withMultipliedAlpha(alpha));
        drawPresetWithLsb(g, label.getText(), getLabelFont(label),
                          getLabelBorderSize(label).subtractedFrom(label.getLocalBounds()),
                          label.getMinimumHorizontalScale());
        g.setColour(label.findColour(juce::Label::outlineColourId).withMultipliedAlpha(alpha));
        g.drawRect(label.getLocalBounds());
    }

    // Tooltips aligned on the left (texts of several lines), the current value being in bold after the help, otherwise as
    // LookAndFeel_V4
    juce::TextLayout layoutTooltipText(const juce::String &text, juce::Colour colour)
    {
        juce::AttributedString attributedText;
        attributedText.setWordWrap(juce::AttributedString::WordWrap::byWord);
        attributedText.setJustification(juce::Justification::left);
        juce::FontOptions font = juce::FontOptions(13.0f).withMetricsKind(getDefaultMetricsKind());
        const juce::String mark = juce::String::charToString(TOOLTIP_VALUE_MARK);
        attributedText.append(text.upToFirstOccurrenceOf(mark, false, false), font, colour);
        attributedText.append(text.fromFirstOccurrenceOf(mark, false, false), font.withStyleFlags(juce::Font::bold),
                              colour);
        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths(attributedText, 400.0f);
        return layout;
    }

    juce::Rectangle<int> getTooltipBounds(const juce::String &tipText, juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        juce::TextLayout layout = layoutTooltipText(tipText, juce::Colours::black);
        int width = static_cast<int>(layout.getWidth() + 14.0f);
        int height = static_cast<int>(layout.getHeight() + 6.0f);
        return juce::Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (width + 12) : screenPos.x + 24,
                                    screenPos.y > parentArea.getCentreY() ? screenPos.y - (height + 6) : screenPos.y + 6,
                                    width, height).constrainedWithin(parentArea);
    }

    void drawTooltip(juce::Graphics &g, const juce::String &text, int width, int height) override
    {
        juce::Rectangle<float> bounds(static_cast<float>(width), static_cast<float>(height));
        g.setColour(findColour(juce::TooltipWindow::backgroundColourId));
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(findColour(juce::TooltipWindow::outlineColourId));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);
        layoutTooltipText(text, findColour(juce::TooltipWindow::textColourId)).draw(g, bounds.reduced(7.0f, 3.0f));
    }

    // Buttons of a slider with increment and decrement buttons, drawn inside its field (see FieldSlider)
    juce::Button * createSliderButton(juce::Slider &, bool isIncrement) override
    {
        juce::TextButton * button = new juce::TextButton(isIncrement ? "+" : "-");
        button->setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        button->setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        return button;
    }

    static int getToggleButtonWidth(const juce::ToggleButton &button)
    {
        return juce::GlyphArrangement::getStringWidthInt(juce::Font(juce::FontOptions(TOGGLE_FONT_SIZE)),
                                                         button.getButtonText()) +
               juce::roundToInt(1.1f * TOGGLE_FONT_SIZE) + 16;
    }
};

/// Presets of the soundfont, one being played by all channels

class PluginEditor::PresetList: public juce::ListBox,
                                private juce::ListBoxModel
{
public:
    explicit PresetList(const PluginEditor &editor) :
        juce::ListBox("Presets"),
        _editor(editor),
        _isUpdating(false)
    {
        setModel(this);
        setRowHeight(22);
        setOutlineThickness(1);
    }

    std::function<void(int program)> onSelection;

    void setPresets(const std::vector<PluginEngine::Preset> &presets, int selectedProgram)
    {
        _isUpdating = true;
        _presets = presets;
        updateContent();
        deselectAllRows();
        for (size_t i = 0; i < _presets.size(); i++)
        {
            if (_presets[i].program == selectedProgram)
            {
                selectRow(static_cast<int>(i));
                break;
            }
        }
        repaint();
        _isUpdating = false;
    }

    // Row selected in the middle of the list, if possible
    void showSelection()
    {
        int row = getSelectedRow();
        if (row >= 0)
            getViewport()->setViewPosition(0, juce::jmax(0, row * getRowHeight() + getRowHeight() / 2 -
                                                                getViewport()->getMaximumVisibleHeight() / 2));
    }

private:
    int getNumRows() override
    {
        return static_cast<int>(_presets.size());
    }

    void paintListBoxItem(int row, juce::Graphics &g, int width, int height, bool isSelected) override
    {
        if (row < 0 || row >= getNumRows())
            return;
        g.fillAll(isSelected ? HIGHLIGHT_COLOR : (row % 2 == 0 ? LIST_COLOR : ALTERNATIVE_COLOR));
        g.setColour(isSelected ? HIGHLIGHTED_TEXT_COLOR : TEXT_COLOR);
        g.setFont(juce::FontOptions(14.0f));
        juce::String text = _editor.getPresetText(_presets[static_cast<size_t>(row)].program);
        if (isPresetWithLsb(text))
            drawPresetWithLsb(g, text, g.getCurrentFont(), juce::Rectangle<int>(8, 0, width - 12, height), 1.0f);
        else
            g.drawText(text, 8, 0, width - 12, height, juce::Justification::centredLeft, true);
    }

    void selectedRowsChanged(int row) override
    {
        if (!_isUpdating && onSelection && row >= 0 && row < getNumRows())
            onSelection(_presets[static_cast<size_t>(row)].program);
    }

    const PluginEditor &_editor;
    std::vector<PluginEngine::Preset> _presets;
    bool _isUpdating;
};

/// A MIDI channel: preset forced or chosen by the program changes, preset played and activity

class PluginEditor::ChannelRow: public juce::Component
{
public:
    explicit ChannelRow(int channel) :
        _channel(channel),
        _lastActivity(0),
        _litFrames(0),
        _playedProgram(-2)
    {
        _numberLabel.setText(juce::String(channel + 1), juce::dontSendNotification);
        _numberLabel.setJustificationType(juce::Justification::centredRight);
        _numberLabel.setColour(juce::Label::textColourId, DIM_TEXT_COLOR);
        addAndMakeVisible(_numberLabel);
        _programBox.onChange = [this] {
            int id = _programBox.getSelectedId();
            if (onProgramChange && id > 0)
                onProgramChange(_channel, id == 1 ? -1 : id - 2);
        };
        addAndMakeVisible(_programBox);
        _playedLabel.setColour(juce::Label::textColourId, DIM_TEXT_COLOR);
        _playedLabel.setFont(juce::FontOptions(13.0f));
        addAndMakeVisible(_playedLabel);
    }

    std::function<void(int channel, int program)> onProgramChange;

    void setPresets(const PluginEditor &editor, const std::vector<PluginEngine::Preset> &presets, int program)
    {
        _programBox.setTooltip(tr("Instrument played by the channel, or the one chosen by the program changes "
                                  "it receives"));
        _programBox.clear(juce::dontSendNotification);
        _programBox.addItem(_channel == 9 ? tr("Program change (drums)") : tr("Program change"), 1);
        bool found = (program < 0);
        for (const PluginEngine::Preset &preset : presets)
        {
            _programBox.addItem(editor.getPresetText(preset.program), preset.program + 2);
            found = found || preset.program == program;
        }
        if (!found)
            _programBox.addItem(editor.getPresetText(program), program + 2);
        _programBox.setSelectedId(program < 0 ? 1 : program + 2, juce::dontSendNotification);
        _playedProgram = -2; // Updated by the next update
    }

    // Preset played and activity, a light being on when a note starts
    void update(const PluginEditor &editor, int playedProgram, uint32_t activity)
    {
        if (playedProgram != _playedProgram)
        {
            _playedProgram = playedProgram;
            _playedLabel.setText(playedProgram < 0 ? juce::String("-") : editor.getPresetText(playedProgram),
                                 juce::dontSendNotification);
        }
        if (activity != _lastActivity)
        {
            _lastActivity = activity;
            _litFrames = 4;
            repaint();
        }
        else if (_litFrames > 0 && --_litFrames == 0)
            repaint();
    }

    void paint(juce::Graphics &g) override
    {
        g.setColour(_litFrames > 0 ? HIGHLIGHT_COLOR : LIST_COLOR);
        g.fillEllipse(_light.toFloat());
        g.setColour(OUTLINE_COLOR);
        g.drawEllipse(_light.toFloat(), 1.0f);
    }

    void resized() override
    {
        juce::Rectangle<int> area = getLocalBounds().reduced(0, 2);
        _numberLabel.setBounds(area.removeFromLeft(28));
        _light = area.removeFromRight(18).withSizeKeepingCentre(9, 9);
        _programBox.setBounds(area.removeFromLeft(area.getWidth() * 3 / 5).reduced(2, 0));
        _playedLabel.setBounds(area);
    }

private:
    int _channel;
    juce::Label _numberLabel;
    juce::ComboBox _programBox;
    juce::Label _playedLabel;
    juce::Rectangle<int> _light;
    uint32_t _lastActivity;
    int _litFrames;
    int _playedProgram;
};

/// A rotary knob attached to a parameter

struct PluginEditor::Knob
{
    // Possibly moved by steps larger than the ones of its parameter (the gain by 0.5 dB, the host giving any value)
    class Slider: public juce::Slider
    {
    public:
        double step = 0.0;

        double snapValue(double attemptedValue, DragMode dragMode) override
        {
            if (step <= 0.0)
                return attemptedValue;
            double snapped = std::round(attemptedValue / step) * step;

            // A notch of the wheel moves by one step at least
            double current = getValue();
            if (dragMode == notDragging && std::abs(snapped - current) < 1e-9 && std::abs(attemptedValue - current) > 1e-9)
                snapped += attemptedValue > current ? step : -step;
            return juce::jlimit(getMinimum(), getMaximum(), snapped);
        }
    };

    Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/// Response to the velocity (0 to 127 from left to right): lowering of the filter cutoff by the default modulator, or
/// velocity played after the curve

class PluginEditor::VelocityGraph: public juce::Component,
                                   public juce::SettableTooltipClient
{
public:
    enum Type
    {
        TYPE_FILTER, // Value: modulator applied (VelToFilterType, not automatic), the cutoff being lowered by up to 2 octaves
        TYPE_CURVE   // Value: curve from -100 to 100 (PluginEngine::getCurvedVelocity)
    };

    explicit VelocityGraph(Type type) :
        _type(type),
        _value(type == TYPE_FILTER ? 1 : 0)
    {
        setInterceptsMouseClicks(true, false); // Tooltip
    }

    void setValue(int value)
    {
        if (value != _value)
        {
            _value = value;
            repaint();
        }
    }

    void paint(juce::Graphics &g) override
    {
        juce::Rectangle<float> box = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(LIST_COLOR);
        g.fillRoundedRectangle(box, 3.0f);
        g.setColour(OUTLINE_COLOR);
        g.drawRoundedRectangle(box, 3.0f, 1.0f);
        juce::Rectangle<float> plot = box.reduced(6.0f, 5.0f);
        if (plot.getWidth() < 4.0f || plot.getHeight() < 4.0f)
            return;
        auto getX = [&plot](int velocity) { return plot.getX() + plot.getWidth() * static_cast<float>(velocity) / 127.0f; };
        auto getY = [&plot](float level) { return plot.getBottom() - plot.getHeight() * level; };

        // Reference: unchanged velocity, or the middle velocity (jump of the modulator 2.01)
        const float dashes[2] = { 3.0f, 3.0f };
        g.setColour(OUTLINE_COLOR);
        if (_type == TYPE_CURVE)
            g.drawDashedLine(juce::Line<float>(getX(0), getY(0.0f), getX(127), getY(1.0f)), dashes, 2);
        else
            g.drawDashedLine(juce::Line<float>(getX(64), plot.getY(), getX(64), plot.getBottom()), dashes, 2);

        // Response, the jump of the modulator 2.01 being vertical
        juce::Path path;
        for (int velocity = 0; velocity <= 127; velocity++)
        {
            float x = getX(velocity);
            float y = getY(getLevel(velocity));
            if (velocity == 0)
                path.startNewSubPath(x, y);
            else
            {
                if (_type == TYPE_FILTER && _value == 0 && velocity == 64)
                    path.lineTo(x, getY(getLevel(63)));
                path.lineTo(x, y);
            }
        }
        g.setColour(HIGHLIGHT_COLOR);
        g.strokePath(path, juce::PathStrokeType(1.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    }

private:
    // From 0 (bottom) to 1 (top)
    float getLevel(int velocity) const
    {
        if (_type == TYPE_CURVE)
            return static_cast<float>(PluginEngine::getCurvedVelocity(velocity, _value)) / 127.0f;

        // Linear source (velocity / 128), descending, possibly multiplied by a descending switch (2.01): -2400 cents
        if (_value == 2 || (_value == 0 && velocity >= 64))
            return 1.0f;
        return static_cast<float>(velocity) / 128.0f;
    }

    Type _type;
    int _value;
};

/// Shape of the envelope, the durations being compressed (square root) so that the short and the long stages can be
/// seen. Relative mode: envelope of an example of sound (dashed) and envelope played (colored). Fixed mode: envelope
/// played, the stages keeping the values of the soundfont being the ones of the example (dashed).

class PluginEditor::EnvelopeGraph: public juce::Component,
                                   public juce::SettableTooltipClient
{
public:
    EnvelopeGraph() :
        _isFixed(false)
    {
        setInterceptsMouseClicks(true, false); // Tooltip
        for (float &value : _values)
            value = NAN;
    }

    // Values of the parameters of a mode, in the order of the stages (EnvelopeStage)
    void setValues(bool isFixed, const float values[ENVELOPE_STAGE_COUNT])
    {
        bool hasChanged = (isFixed != _isFixed);
        for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
            hasChanged = hasChanged || std::memcmp(&values[stage], &_values[stage], sizeof(float)) != 0;
        if (!hasChanged)
            return;
        _isFixed = isFixed;
        for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
            _values[stage] = values[stage];
        repaint();
    }

    void paint(juce::Graphics &g) override
    {
        juce::Rectangle<float> box = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(LIST_COLOR);
        g.fillRoundedRectangle(box, 3.0f);
        g.setColour(OUTLINE_COLOR);
        g.drawRoundedRectangle(box, 3.0f, 1.0f);
        juce::Rectangle<float> plot = box.reduced(6.0f, 6.0f);
        if (plot.getWidth() < 8.0f || plot.getHeight() < 8.0f)
            return;

        // Example and envelope played (the values of the example being kept for the stages following the soundfont)
        Envelope example;
        Envelope played = example;
        for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
        {
            float value = _values[stage];
            if (std::isnan(value) || PluginProcessor::isSoundfontEnvelopeValue(stage, _isFixed, value))
            {
                played.isExample[stage] = true;
                continue;
            }
            if (stage == ENVELOPE_SUSTAIN)
                played.durations[stage] = _isFixed ? value : juce::jmin(0.0f, example.durations[stage] + value);
            else
                played.durations[stage] = _isFixed ? 0.001f * value : example.durations[stage] * value;
        }

        // Same time scale for both envelopes
        float width = played.getWidth();
        if (!_isFixed)
            width = juce::jmax(width, example.getWidth());
        float scale = plot.getWidth() / width;

        const float dashes[2] = { 3.0f, 3.0f };
        auto stroke = [&g, &dashes](const juce::Path &path, bool isExample) {
            juce::PathStrokeType type(isExample ? 1.0f : 1.5f, juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);
            if (isExample)
            {
                juce::Path dashed;
                type.createDashedStroke(dashed, path, dashes, 2);
                g.setColour(OUTLINE_COLOR.brighter(0.3f));
                g.fillPath(dashed);
            }
            else
            {
                g.setColour(HIGHLIGHT_COLOR);
                g.strokePath(path, type);
            }
        };
        if (!_isFixed)
        {
            juce::Path paths[ENVELOPE_STAGE_COUNT];
            juce::Path path;
            example.getPaths(plot, scale, paths);
            for (const juce::Path &stagePath : paths)
                path.addPath(stagePath);
            stroke(path, true);
        }
        juce::Path paths[ENVELOPE_STAGE_COUNT];
        played.getPaths(plot, scale, paths);
        for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
            if (_isFixed && played.isExample[stage])
                stroke(paths[stage], true);
        for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
            if (!_isFixed || !played.isExample[stage])
                stroke(paths[stage], false);
    }

private:
    // Durations of the attack, the decay and the release in s, sustain level in dB (index ENVELOPE_SUSTAIN), the
    // sustain being drawn with the duration SUSTAIN_DURATION
    struct Envelope
    {
        float durations[ENVELOPE_STAGE_COUNT] = { 0.1f, 0.4f, -6.0f, 0.4f };
        bool isExample[ENVELOPE_STAGE_COUNT] = { false, false, false, false };

        static constexpr float SUSTAIN_DURATION = 0.4f;

        float getStageWidth(int stage) const
        {
            float duration = (stage == ENVELOPE_SUSTAIN) ? SUSTAIN_DURATION : juce::jmax(0.0f, durations[stage]);

            // Decay and release: durations of a decrease of 96 dB, the decay being stopped by the sustain level from
            // which the release begins
            float decayRatio = juce::jlimit(0.0f, 1.0f, -durations[ENVELOPE_SUSTAIN] / 96.0f);
            if (stage == ENVELOPE_DECAY)
                duration *= decayRatio;
            else if (stage == ENVELOPE_RELEASE)
                duration *= 1.0f - decayRatio;
            return std::sqrt(duration);
        }

        float getWidth() const
        {
            float width = 0.0f;
            for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
                width += getStageWidth(stage);
            return width;
        }

        // A path for each stage: linear attack, decay being a straight line in dB until the sustain level (the levels
        // drawn are not in dB), release reaching the silence exponentially
        void getPaths(juce::Rectangle<float> plot, float scale, juce::Path paths[ENVELOPE_STAGE_COUNT]) const
        {
            float sustain = std::pow(10.0f, 0.05f * durations[ENVELOPE_SUSTAIN]);
            auto getY = [&plot](float level) { return plot.getBottom() - plot.getHeight() * level; };
            auto getCurve = [](float position) { // From 1 to 0
                return (std::exp(-5.0f * position) - std::exp(-5.0f)) / (1.0f - std::exp(-5.0f));
            };
            float x = plot.getX();
            for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
            {
                float stageWidth = scale * getStageWidth(stage);
                juce::Path &path = paths[stage];
                if (stage == ENVELOPE_ATTACK || stage == ENVELOPE_SUSTAIN)
                {
                    path.startNewSubPath(x, getY(stage == ENVELOPE_ATTACK ? 0.0f : sustain));
                    path.lineTo(x + stageWidth, getY(stage == ENVELOPE_ATTACK ? 1.0f : sustain));
                }
                else
                {
                    const int pointCount = 24;
                    for (int i = 0; i <= pointCount; i++)
                    {
                        float position = static_cast<float>(i) / pointCount;
                        float level = (stage == ENVELOPE_DECAY) ? std::pow(sustain, position) : sustain * getCurve(position);
                        juce::Point<float> point(x + stageWidth * position, getY(level));
                        if (i == 0)
                            path.startNewSubPath(point);
                        else
                            path.lineTo(point);
                    }
                }
                x += stageWidth;
            }
        }
    };

    bool _isFixed;
    float _values[ENVELOPE_STAGE_COUNT];
};

/// Switch on the right side of the title of a group: a track with a thumb on the right, colored, if it is on

class PluginEditor::SwitchButton: public juce::Button
{
public:
    SwitchButton() :
        juce::Button("Switch")
    {
        setClickingTogglesState(true);
    }

    void paintButton(juce::Graphics &g, bool shouldDrawButtonAsHighlighted, bool) override
    {
        bool isSwitchedOn = getToggleState();
        juce::Rectangle<float> track = getLocalBounds().toFloat().withSizeKeepingCentre(28.0f, 14.0f);
        juce::Colour trackColour = isSwitchedOn ? HIGHLIGHT_COLOR : OUTLINE_COLOR;
        g.setColour(shouldDrawButtonAsHighlighted ? trackColour.brighter(0.2f) : trackColour);
        g.fillRoundedRectangle(track, 7.0f);
        juce::Rectangle<float> thumb = track.reduced(2.0f).withWidth(10.0f);
        if (isSwitchedOn)
            thumb.setX(track.getRight() - 12.0f);
        g.setColour(TEXT_COLOR);
        g.fillEllipse(thumb);
    }
};

/// List whose item is changed by the mouse wheel: one item per notch, the wheel going up selecting the item above, the
/// disabled items being skipped (as with the arrow keys)

void PluginEditor::WheelComboBox::mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &wheel)
{
    // Over the text, the event comes twice: given by the label to its parent, and to the combo box listening to the
    // label (event of the label, ignored as ComboBox does)
    if (event.eventComponent != this)
        return;
    if (isPopupActive() || !isEnabled())
    {
        juce::ComboBox::mouseWheelMove(event, wheel); // Given to the parent
        return;
    }

    int steps = PluginTemperamentKeyboard::getWheelSteps(wheel, _wheelDelta);
    int direction = steps > 0 ? -1 : 1;
    int index = getSelectedItemIndex();
    int itemCount = getNumItems();
    for (int i = index + direction; steps != 0 && i >= 0 && i < itemCount; i += direction)
    {
        if (isItemEnabled(getItemId(i)))
        {
            index = i;
            steps += direction;
        }
    }
    if (index != getSelectedItemIndex())
        setSelectedItemIndex(index);
}

/// Tooltips, the ones showing a current value staying visible while the mouse wheel changes it (JUCE updates their text)

void PluginEditor::TooltipWindow::mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &)
{
    if (!getTipFor(*event.eventComponent).containsChar(TOOLTIP_VALUE_MARK))
        hideTip();
}

/// Slider with increment and decrement buttons drawn as a field (as a combo box): its text and its buttons in a frame,
/// separated by a line

class PluginEditor::FieldSlider: public juce::Slider
{
public:
    FieldSlider()
    {
        addMouseListener(&_textWheel, true);
    }

    ~FieldSlider() override
    {
        removeMouseListener(&_textWheel);
    }

    void paint(juce::Graphics &g) override
    {
        juce::Rectangle<float> box = getLocalBounds().toFloat();
        g.setColour(BUTTON_COLOR);
        g.fillRoundedRectangle(box, 3.0f);
        g.setColour(OUTLINE_COLOR);
        g.drawRoundedRectangle(box.reduced(0.5f), 3.0f, 1.0f);
        float x = static_cast<float>(getTextBoxWidth()) + 0.5f;
        g.drawLine(x, 4.0f, x, box.getBottom() - 4.0f, 1.0f);
    }

private:
    // The wheel over the text also changes the value by steps of the interval (the text box of JUCE ignores it)
    struct TextWheel: public juce::MouseListener
    {
        void mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &wheel) override
        {
            juce::Slider * slider = dynamic_cast<juce::Slider *>(event.eventComponent->getParentComponent());
            if (slider != nullptr && dynamic_cast<juce::Label *>(event.eventComponent) != nullptr)
                slider->mouseWheelMove(event.getEventRelativeTo(slider), wheel);
        }
    };
    TextWheel _textWheel;
};

/// Slider drawn as a field (as a combo box) filled from its left side up to its value, its text in the middle

class PluginEditor::BarSlider: public juce::Slider
{
public:
    BarSlider() :
        juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft) // Text box over the bar
    {
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    }

    void paint(juce::Graphics &g) override
    {
        juce::Rectangle<float> box = getLocalBounds().toFloat();
        g.setColour(BUTTON_COLOR);
        g.fillRoundedRectangle(box, 3.0f);
        float proportion = static_cast<float>(valueToProportionOfLength(getValue()));
        if (proportion > 0.0f)
        {
            juce::Graphics::ScopedSaveState state(g);
            g.reduceClipRegion(box.withWidth(box.getWidth() * proportion).toNearestInt());
            g.setColour(HIGHLIGHT_COLOR.withAlpha(isEnabled() ? 0.5f : 0.2f));
            g.fillRoundedRectangle(box, 3.0f);
        }
        g.setColour(OUTLINE_COLOR);
        g.drawRoundedRectangle(box.reduced(0.5f), 3.0f, 1.0f);
    }
};

/// Information shown by the tooltip of a small "i" in a circle

class PluginEditor::InfoIcon: public juce::Component,
                              public juce::SettableTooltipClient
{
public:
    void paint(juce::Graphics &g) override
    {
        juce::Rectangle<float> circle = getLocalBounds().toFloat().withSizeKeepingCentre(13.0f, 13.0f);
        g.setColour(DIM_TEXT_COLOR);
        g.drawEllipse(circle.reduced(0.5f), 1.0f);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("i", circle, juce::Justification::centred, false);
    }
};

/// Spinner shown while a soundfont is read

class PluginEditor::LoadingSpinner: public juce::Component,
                                    public juce::SettableTooltipClient,
                                    private juce::Timer
{
public:
    void visibilityChanged() override
    {
        if (isVisible())
            startTimerHz(30);
        else
            stopTimer();
    }

    void paint(juce::Graphics &g) override
    {
        // An arc turning once per second on a circle
        juce::Rectangle<float> circle = getLocalBounds().toFloat().withSizeKeepingCentre(14.0f, 14.0f).reduced(1.0f);
        g.setColour(OUTLINE_COLOR);
        g.drawEllipse(circle, 2.0f);
        float angle = juce::MathConstants<float>::twoPi * static_cast<float>(juce::Time::getMillisecondCounter() % 1000) /
                      1000.0f;
        juce::Path arc;
        arc.addCentredArc(circle.getCentreX(), circle.getCentreY(), circle.getWidth() / 2.0f, circle.getHeight() / 2.0f,
                          angle, 0.0f, 0.5f * juce::MathConstants<float>::pi, true);
        g.setColour(HIGHLIGHT_COLOR);
        g.strokePath(arc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    void timerCallback() override { repaint(); }
};

/// Widths of the groups on the right side

struct PluginEditor::RightWidths
{
    int column; // The widest row
    int tuning;
    int velocityCurve;
    int velocityFilter;
};

/// Editor

PluginEditor::PluginEditor(PluginProcessor &pluginProcessor) :
    AudioProcessorEditor(&pluginProcessor),
    _processor(pluginProcessor),
    _lookAndFeel(new LookAndFeel()),
    _languageVersion(-1),
    _isDragging(false),
    _isEnvelopeFixed(false),
    _keyboard(pluginProcessor.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(_lookAndFeel.get());
    _tooltipWindow.setLookAndFeel(_lookAndFeel.get()); // Window of the desktop, not a child of the editor
    _logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);

    // Soundfont
    _loadingSpinner.reset(new LoadingSpinner());
    addChildComponent(_loadingSpinner.get());
    _soundfontLabel.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    addAndMakeVisible(_soundfontLabel);
    _messageLabel.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(_messageLabel);
    _openButton.onClick = [this] { openFile(); };
    addAndMakeVisible(_openButton);
    _recentButton.setButtonText(juce::String::fromUTF8("\xe2\x96\xbe"));
    _recentButton.onClick = [this] { showRecentFiles(); };
    addAndMakeVisible(_recentButton);
    _openButton.setConnectedEdges(juce::Button::ConnectedOnRight); // One button with the arrow of the recent files
    _recentButton.setConnectedEdges(juce::Button::ConnectedOnLeft);

    // Presets played
    _onePresetButton.setClickingTogglesState(false);
    _onePresetButton.onClick = [this] { setMode(PluginEngine::MODE_ONE_PRESET); };
    addAndMakeVisible(_onePresetButton);
    _channelsButton.onClick = [this] { setMode(PluginEngine::MODE_CHANNELS); };
    addAndMakeVisible(_channelsButton);
    _mpeButton.setButtonText("MPE");
    _mpeButton.onClick = [this] { setMode(PluginEngine::MODE_MPE); };
    addAndMakeVisible(_mpeButton);
    _presetList.reset(new PresetList(*this));
    _presetList->onSelection = [this](int program) { _processor.getEngine().setProgram(program); };
    addAndMakeVisible(_presetList.get());
    for (int channel = 0; channel < 16; channel++)
    {
        _channelRows.emplace_back(new ChannelRow(channel));
        _channelRows.back()->onProgramChange = [this](int channelNumber, int program) {
            _processor.getEngine().setChannelProgram(channelNumber, program);
        };
        _channelContainer.addAndMakeVisible(_channelRows.back().get());
    }
    _channelViewport.setViewedComponent(&_channelContainer, false);
    _channelViewport.setScrollBarsShown(true, false);
    addChildComponent(_channelViewport);

    // Gain in the header, its value shown when the mouse is over it, knobs of the effects and of the envelope (names in
    // updateTexts), the arcs of the relative envelope starting from the values following the soundfont
    for (const char * parameterId : { "gain", "reverbLevel", "reverbSize", "reverbWidth", "reverbDamping",
                                      "chorusLevel", "chorusDepth", "chorusFrequency" })
        addKnob(parameterId);
    for (size_t i = 0; i < std::size(ENVELOPE_PARAMETER_IDS); i++)
    {
        Knob * knob = addKnob(ENVELOPE_PARAMETER_IDS[i]);
        if (i < ENVELOPE_STAGE_COUNT)
            knob->slider.getProperties().set("neutral", i == ENVELOPE_SUSTAIN ? 0.0 : 1.0);
    }
    Knob::Slider &gainSlider = _knobs[0]->slider;
    gainSlider.step = 0.5;
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 20);
    gainSlider.getProperties().set("bipolar", true);
    gainSlider.textFromValueFunction = [](double gain) { // After the attachment, which sets its own conversions
        return (juce::roundToInt(10.0 * gain) > 0 ? "+" : "") + juce::String(gain, 1) + " dB";
    };
    gainSlider.valueFromTextFunction = [](const juce::String &text) { return text.getDoubleValue(); };
    gainSlider.updateText();
    _knobs[0]->label.setJustificationType(juce::Justification::centredRight);

    // Play mode, the glide being shown with the legato (created first: the attachment of the play mode updates it)
    _glideSlider.reset(new BarSlider());
    addChildComponent(_glideSlider.get());
    _glideAttachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
        _processor.getParameterState(), "glideTime", *_glideSlider)); // Texts of the parameter ("Off", durations)
    juce::StringArray playModeNames = PluginProcessor::getPlayModeNames();
    for (int i = 0; i < playModeNames.size(); i++)
        _playModeBox.addItem(playModeNames[i], i + 1);
    addAndMakeVisible(_playModeBox);
    _playModeBox.onChange = [this] { updatePlayMode(); };
    _playModeAttachment.reset(new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
        _processor.getParameterState(), "playMode", _playModeBox));
    updatePlayMode();

    // Tuning: note of the reference pitch and its frequency, the parameter being the frequency of A4
    for (juce::Label * label : { &_referencePitchLabel, &_transpositionLabel, &_tonalityLabel })
    {
        label->setFont(juce::FontOptions(13.0f));
        addAndMakeVisible(label);
    }
    for (int key : { 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 11, 10 }) // A4 to A#3 (highest at the top), C4 = 60
        _referencePitchKeyBox.addItem(juce::MidiMessage::getMidiNoteName(key <= 9 ? 60 + key : 48 + key, true, true, 4),
                                      key + 1);
    _referencePitchKeyBox.onChange = [this] {
        if (_referencePitchKeyBox.getSelectedId() > 0)
        {
            _processor.setReferencePitchKey(_referencePitchKeyBox.getSelectedId() - 1);
            _referencePitchSlider->updateText();
            updateTuning();
        }
    };
    addAndMakeVisible(_referencePitchKeyBox);
    _equalLabel.setText("=", juce::dontSendNotification);
    _equalLabel.setJustificationType(juce::Justification::centred);
    _equalLabel.setBorderSize(juce::BorderSize<int>(0));
    addAndMakeVisible(_equalLabel);
    _referencePitchSlider.reset(new FieldSlider());
    _referencePitchSlider->setSliderStyle(juce::Slider::IncDecButtons);
    _referencePitchSlider->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 70, TUNING_ROW_HEIGHT);
    _referencePitchSlider->setIncDecButtonsMode(juce::Slider::incDecButtonsDraggable_Vertical);
    _referencePitchSlider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    _referencePitchSlider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(_referencePitchSlider.get());
    _referencePitchAttachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
        _processor.getParameterState(), "tuning", *_referencePitchSlider));
    _referencePitchSlider->textFromValueFunction = [this](double frequencyA4) { // After the attachment, which sets its own
        return juce::String(frequencyA4 * PluginProcessor::getRatioToA4(_processor.getReferencePitchKey()), 1) + " Hz";
    };
    _referencePitchSlider->valueFromTextFunction = [this](const juce::String &text) {
        return text.getDoubleValue() / PluginProcessor::getRatioToA4(_processor.getReferencePitchKey());
    };
    _referencePitchSlider->updateText();

    // Transposition, the highest at the top (attached by identifier: the attachment of JUCE uses the indexes)
    for (int semitones = 24; semitones >= -24; semitones--)
        _transpositionBox.addItem((semitones > 0 ? "+" : "") + juce::String(semitones), semitones + 25);
    addAndMakeVisible(_transpositionBox);
    _transpositionAttachment.reset(new juce::ParameterAttachment(
        *_processor.getParameterState().getParameter("transpose"), [this](float semitones) {
            _transpositionBox.setSelectedId(juce::roundToInt(semitones) + 25, juce::dontSendNotification);
        }));
    _transpositionBox.onChange = [this] {
        if (_transpositionBox.getSelectedId() > 0)
            _transpositionAttachment->setValueAsCompleteGesture(static_cast<float>(_transpositionBox.getSelectedId() - 25));
    };
    _transpositionAttachment->sendInitialUpdate();

    // Switches of the groups that can be collapsed
    for (int group = 0; group < GROUP_COUNT; group++)
    {
        _switches[group].reset(new SwitchButton());
        addAndMakeVisible(_switches[group].get());
        _switchAttachments[group].reset(new juce::AudioProcessorValueTreeState::ButtonAttachment(
            _processor.getParameterState(), SWITCH_IDS[group], *_switches[group]));
        _switches[group]->onClick = [this] { updateGroups(); }; // After the first state given by the attachment
        _isGroupExpanded[group] = _switches[group]->getToggleState();
    }

    // Temperaments and scales
    addAndMakeVisible(_temperamentBox);
    _temperamentAttachment.reset(new juce::ParameterAttachment(
        *_processor.getParameterState().getParameter("temperament"), [this](float value) {
            _temperamentBox.setSelectedId(juce::roundToInt(value) + 1, juce::dontSendNotification);
        }));
    _temperamentBox.onChange = [this] {
        if (_temperamentBox.getSelectedId() > 0)
            _temperamentAttachment->setValueAsCompleteGesture(static_cast<float>(_temperamentBox.getSelectedId() - 1));
        updateTuning();
    };
    fillTemperamentBox();
    int id = 1;
    for (const char * key : { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" })
        _temperamentKeyBox.addItem(key, id++);
    addAndMakeVisible(_temperamentKeyBox);
    _temperamentKeyAttachment.reset(new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
        _processor.getParameterState(), "temperamentKey", _temperamentKeyBox));
    _playUnusedNotesButton.onClick = [this] { _processor.setPlayUnusedNotes(_playUnusedNotesButton.getToggleState()); };
    addAndMakeVisible(_playUnusedNotesButton);
    _temperamentKeyboard.reset(new PluginTemperamentKeyboard(HIGHLIGHT_COLOR));
    _temperamentKeyboard->onEdit = [this] { onTemperamentEdited(); };
    _temperamentKeyboard->onTonalityRequested = [this](int key) { _temperamentKeyBox.setSelectedItemIndex(key); };
    addAndMakeVisible(_temperamentKeyboard.get());

    // Velocity, the graphs following the parameters (changed by the interface or by the host)
    _velocityToFilterLabel.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(_velocityToFilterLabel);
    _velocityToFilterInfo.reset(new InfoIcon());
    addAndMakeVisible(_velocityToFilterInfo.get());
    juce::StringArray velocityToFilterNames = PluginProcessor::getVelocityToFilterNames();
    for (int type : { VEL_TO_FILTER_AUTO, VEL_TO_FILTER_2_01, VEL_TO_FILTER_2_04, VEL_TO_FILTER_NONE })
        _velocityToFilterBox.addItem(velocityToFilterNames[type], type + 1);
    addAndMakeVisible(_velocityToFilterBox);
    _velocityToFilterGraph.reset(new VelocityGraph(VelocityGraph::TYPE_FILTER));
    addAndMakeVisible(_velocityToFilterGraph.get());
    _velocityToFilterAttachment.reset(new juce::ParameterAttachment(
        *_processor.getParameterState().getParameter("velocityToFilter"), [this](float value) {
            _velocityToFilterBox.setSelectedId(juce::roundToInt(value) + 1, juce::dontSendNotification);
            updateVelocityToFilter();
        }));
    _velocityToFilterBox.onChange = [this] {
        if (_velocityToFilterBox.getSelectedId() > 0)
            _velocityToFilterAttachment->setValueAsCompleteGesture(
                static_cast<float>(_velocityToFilterBox.getSelectedId() - 1));
        updateVelocityToFilter();
    };
    _velocityToFilterAttachment->sendInitialUpdate();
    _velocityCurveLabel.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(_velocityCurveLabel);
    _velocityCurveSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    _velocityCurveSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    _velocityCurveSlider.setPopupDisplayEnabled(true, false, this); // Value while dragging
    _velocityCurveSlider.getProperties().set("neutral", 0.0); // Filled from the middle (linear) to the curve chosen
    _velocityCurveSlider.setColour(juce::Slider::trackColourId, HIGHLIGHT_COLOR);
    _velocityCurveSlider.setColour(juce::Slider::backgroundColourId, LIST_COLOR);
    addAndMakeVisible(_velocityCurveSlider);
    _velocityCurveGraph.reset(new VelocityGraph(VelocityGraph::TYPE_CURVE));
    addAndMakeVisible(_velocityCurveGraph.get());
    _velocityCurveSlider.onValueChange = [this] { updateVelocityCurve(); };
    _velocityCurveAttachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
        _processor.getParameterState(), "velocityCurve", _velocityCurveSlider));

    // Envelope: mode (relative or fixed, the knobs shown following it) and graph following the knobs (after
    // the other groups: updateGroups shows or hides their contents)
    for (int mode = 0; mode < 2; mode++)
    {
        _envelopeModeButtons[mode].onClick = [this, mode] {
            _envelopeModeAttachment->setValueAsCompleteGesture(static_cast<float>(mode));
        };
        addChildComponent(_envelopeModeButtons[mode]);
    }
    _envelopeModeButtons[0].setConnectedEdges(juce::Button::ConnectedOnRight);
    _envelopeModeButtons[1].setConnectedEdges(juce::Button::ConnectedOnLeft);
    _envelopeGraph.reset(new EnvelopeGraph());
    addChildComponent(_envelopeGraph.get());
    for (size_t knob = FIRST_ENVELOPE_KNOB; knob < _knobs.size(); knob++)
        _knobs[knob]->slider.onValueChange = [this] { updateEnvelope(); };
    _envelopeModeAttachment.reset(new juce::ParameterAttachment(
        *_processor.getParameterState().getParameter("envelopeMode"), [this](float) { updateEnvelope(); }));
    _envelopeModeAttachment->sendInitialUpdate();

    // Keyboard and what is played
    _keyboard.setKeyWidth(14.0f);
    _keyboard.setOctaveForMiddleC(4); // C4 = 60
    _keyboard.setLowestVisibleKey(36);
    addAndMakeVisible(_keyboard);
    _statusLabel.setColour(juce::Label::textColourId, DIM_TEXT_COLOR);
    addAndMakeVisible(_statusLabel);
    _versionLabel.setText(POLYPHONE_VERSION_FULL, juce::dontSendNotification); // Useful in the feedback
    _versionLabel.setFont(juce::FontOptions(13.0f));
    _versionLabel.setColour(juce::Label::textColourId, DIM_TEXT_COLOR);
    _versionLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(_versionLabel);
    _panicButton.onClick = [this] { _processor.getEngine().panic(); };
    addAndMakeVisible(_panicButton);
    _settingsButton.onClick = [this] { showSettings(); };
    addAndMakeVisible(_settingsButton);

    _processor.addChangeListener(this);
    timerCallback(); // Texts (giving the width of the groups), soundfont and what is played

    setResizable(true, true);
    updateResizeLimits();
    setSize(getRightWidths().column + PRESETS_DEFAULT_WIDTH + 26, getRequiredHeight());
    updateGroups(); // Content of the groups collapsed hidden
    _presetList->showSelection(); // Not scrolled when the presets were set, the list having no size yet
    startTimerHz(20);
}

PluginEditor::~PluginEditor()
{
    _processor.removeChangeListener(this);
    _tooltipWindow.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

PluginEditor::Knob * PluginEditor::addKnob(const juce::String &parameterId)
{
    Knob * knob = new Knob();
    _knobs.emplace_back(knob);
    knob->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
    knob->slider.setPopupDisplayEnabled(false, false, this);
    addAndMakeVisible(knob->slider);
    knob->label.setJustificationType(juce::Justification::centred);
    knob->label.setFont(juce::FontOptions(13.0f));
    addAndMakeVisible(knob->label);
    knob->attachment.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(
        _processor.getParameterState(), parameterId, knob->slider));
    return knob;
}

juce::String PluginEditor::getPresetText(int program) const
{
    // The bank has the MSB in its lower byte and the LSB in its upper byte, shown for all presets as soon as one uses it
    int bank = program / 128;
    juce::String text = juce::String(bank & 0xFF).paddedLeft('0', 3) +
                        (_isBankLsbUsed || bank > 0xFF ? "." + juce::String(bank >> 8).paddedLeft('0', 3) : juce::String()) + ":" +
                        juce::String(program % 128).paddedLeft('0', 3);
    for (const PluginEngine::Preset &preset : _presets)
        if (preset.program == program)
            return text + " " + juce::String::fromUTF8(preset.name.c_str());

    // The preset without bank LSB, if any, is played instead (see SynthMidi::findPreset)
    int programWithoutLsb = (bank & 0xFF) * 128 + program % 128;
    if (bank > 0xFF)
        for (const PluginEngine::Preset &preset : _presets)
            if (preset.program == programWithoutLsb)
                return getPresetText(programWithoutLsb);
    return text + " " + tr("(no instrument)");
}

void PluginEditor::fillTemperamentBox()
{
    // Equal temperament, then the categories in the order of their first temperament (same identifiers as the indexes
    // of the parameter plus 1)
    std::function<juce::PopupMenu(const juce::StringArray &)> buildMenu = [&buildMenu](const juce::StringArray &path) {
        juce::PopupMenu menu;
        juce::StringArray subCategories;
        for (size_t i = 0; i < PluginProcessor::getTemperaments().size(); i++)
        {
            juce::StringArray category = PluginProcessor::getTemperamentCategory(i);
            bool inPath = category.size() >= path.size();
            for (int level = 0; level < path.size() && inPath; level++)
                inPath = (category[level] == path[level]);
            if (!inPath)
                continue;
            if (category.size() == path.size())
                menu.addItem(static_cast<int>(i) + 1, PluginProcessor::getTemperamentName(i));
            else if (!subCategories.contains(category[path.size()]))
            {
                if (path.isEmpty() && subCategories.isEmpty())
                    menu.addSeparator();
                subCategories.add(category[path.size()]);
                juce::StringArray subPath = path;
                subPath.add(category[path.size()]);
                menu.addSubMenu(category[path.size()], buildMenu(subPath));
            }
        }
        return menu;
    };

    // Custom temperament at the end, as in the editor
    _temperamentBox.clear(juce::dontSendNotification);
    juce::PopupMenu menu = buildMenu(juce::StringArray());
    menu.addSeparator();
    menu.addItem(PluginProcessor::getCustomTemperamentIndex() + 1,
                 PluginProcessor::getTemperamentName(static_cast<size_t>(PluginProcessor::getCustomTemperamentIndex())));
    *_temperamentBox.getRootMenu() = menu;
    _temperamentAttachment->sendInitialUpdate();
}

void PluginEditor::updateTexts()
{
    _languageVersion = PluginTranslator::getLanguageVersion();

    _openButton.setButtonText(tr("Open..."));
    _openButton.setTooltip(tr("Open a soundfont (sf2, sf3, sfz or dls), which can also be dropped on the window"));
    _recentButton.setTooltip(tr("Recent soundfonts"));
    _onePresetButton.setButtonText(tr("One instrument"));
    _onePresetButton.setTooltip(tr("The same instrument is played on all MIDI channels"));
    _channelsButton.setButtonText(tr("16 channels"));
    _channelsButton.setTooltip(tr("Each MIDI channel plays its instrument, or the one chosen by its program "
                                  "changes (General MIDI)"));
    _mpeButton.setTooltip(tr("The same instrument is played by an MPE controller: each note has its own pitch "
                             "bend, pressure and timbre (lower zone of 15 channels, or the zones given by the "
                             "controller)"));

    // Knobs, in the order of their creation
    const juce::String knobNames[] = {
        tr("Gain"),
        tr("Level", "reverb"), tr("Size", "reverb"), tr("Width", "reverb"), tr("Damping", "reverb"),
        tr("Level", "chorus"), tr("Depth", "chorus"), tr("Frequency", "chorus"),
        tr("Attack", "envelope"), tr("Decay", "envelope"), tr("Sustain", "envelope"), tr("Release", "envelope"),
        tr("Attack", "envelope"), tr("Decay", "envelope"), tr("Sustain", "envelope"), tr("Release", "envelope")
    };
    for (size_t i = 0; i < _knobs.size() && i < std::size(knobNames); i++)
        _knobs[i]->label.setText(knobNames[i], juce::dontSendNotification);

    // Play mode and glide
    juce::StringArray playModeNames = PluginProcessor::getPlayModeNames();
    for (int i = 0; i < playModeNames.size(); i++)
        _playModeBox.changeItemText(i + 1, playModeNames[i]);
    _playModeBox.setTooltip(tr("Poly: the notes are played together.\nMono: one note at a time, each one starting with "
                               "its attack.\nLegato: one note at a time, a note played before the previous one is "
                               "released continuing it without a new attack.\nWhen several keys are held, the latest, "
                               "the highest or the lowest one is heard. The drums and the MPE mode are always "
                               "polyphonic."));
    setSliderTooltip(*_glideSlider, tr("Duration of the pitch glide between two notes played legato"));
    _glideSlider->updateText();

    // Tuning, the tooltips being the same for a label and its control
    _referencePitchLabel.setText(tr("Reference pitch"), juce::dontSendNotification);
    juce::String referencePitchTooltip = tr("Note sounding at this frequency, whatever the temperament");
    for (juce::SettableTooltipClient * client : std::initializer_list<juce::SettableTooltipClient *> {
             &_referencePitchLabel, &_referencePitchKeyBox })
        client->setTooltip(referencePitchTooltip);
    setSliderTooltip(*_referencePitchSlider, referencePitchTooltip);
    _transpositionLabel.setText(tr("Transposition"), juce::dontSendNotification);
    juce::String transpositionTooltip = tr("Transposition in semitones of the notes played, except the drums");
    _transpositionLabel.setTooltip(transpositionTooltip);
    _transpositionBox.setTooltip(transpositionTooltip);
    fillTemperamentBox();
    _temperamentBox.setTooltip(tr("Temperament or scale, transposed to the chosen tonality"));
    _tonalityLabel.setText(tr("Tonality"), juce::dontSendNotification);
    _temperamentKeyBox.setTooltip(tr("Tonality of the temperament (tonic of a scale)"));
    _tonalityLabel.setTooltip(_temperamentKeyBox.getTooltip());
    _playUnusedNotesButton.setButtonText(tr("Play all"));
    _playUnusedNotesButton.setTooltip(tr("Also play the notes not used by the temperament (scale)"));
    _switches[GROUP_TEMPERAMENTS]->setTooltip(tr("Temperament or scale applied (equal temperament otherwise)"));
    _switches[GROUP_ENVELOPE]->setTooltip(tr("Envelope applied to all instruments except the drums (envelopes of the "
                                             "soundfont otherwise)"));
    _switches[GROUP_REVERB]->setTooltip(tr("Reverb enabled"));
    _switches[GROUP_CHORUS]->setTooltip(tr("Chorus enabled"));

    // Velocity, the tooltips being the same for the label, the control and the graph of a setting
    _velocityToFilterLabel.setText(tr("Filter cutoff"), juce::dontSendNotification);
    for (int type : { VEL_TO_FILTER_AUTO, VEL_TO_FILTER_NONE })
        _velocityToFilterBox.changeItemText(type + 1, PluginProcessor::getVelocityToFilterNames()[type]);
    juce::String velocityToFilterTooltip = tr("Default modulator from the velocity to the filter cutoff frequency: the "
                                              "softer the note, the lower the cutoff (up to 2 octaves lower).\nAuto "
                                              "finds the behavior each soundfont has been made for. The other options "
                                              "force one: SoundFont 2.01 (the notes from the velocity 64 are not "
                                              "filtered), SoundFont 2.04 (all the notes are filtered) or Disabled.");
    for (juce::SettableTooltipClient * client : std::initializer_list<juce::SettableTooltipClient *> {
             &_velocityToFilterLabel, _velocityToFilterInfo.get(), &_velocityToFilterBox, _velocityToFilterGraph.get() })
        client->setTooltip(velocityToFilterTooltip);
    _velocityCurveLabel.setText(tr("Curve"), juce::dontSendNotification);
    updateVelocityCurve();

    // Envelope
    juce::StringArray envelopeModeNames = PluginProcessor::getEnvelopeModeNames();
    for (int mode = 0; mode < 2; mode++)
        _envelopeModeButtons[mode].setButtonText(envelopeModeNames[mode]);
    _envelopeModeButtons[0].setTooltip(tr("Durations of the soundfont multiplied and sustain levels raised or lowered: "
                                          "each sound keeps the shape of its envelope. A factor of 1 or a change of 0 dB "
                                          "keeps the soundfont."));
    _envelopeModeButtons[1].setTooltip(tr("Durations and sustain level replacing the ones of the soundfont. A knob "
                                          "turned fully to the left keeps the soundfont."));
    updateEnvelope();

    _panicButton.setButtonText(tr("Panic"));
    _panicButton.setTooltip(tr("Stop all sounds and reset the controllers"));
    _settingsButton.setButtonText(tr("Settings"));

    updateStandaloneTexts();
    refresh();
    if (getHeight() > 0)
    {
        // Width of the groups on the right side in this language
        updateResizeLimits();
        if (getWidth() < getRightWidths().column + PRESETS_MINIMUM_WIDTH + 26)
            setSize(getRightWidths().column + PRESETS_MINIMUM_WIDTH + 26, getHeight());
    }
    resized(); // Widths of the buttons
    repaint(); // Titles of the groups
}

void PluginEditor::parentHierarchyChanged()
{
    AudioProcessorEditor::parentHierarchyChanged();
    updateStandaloneTexts();
}

void PluginEditor::updateStandaloneTexts()
{
    // The button "Options" of the window of the standalone application is not translated by JUCE (the items of its
    // menu are): it is the only text button of the window
    if (_processor.wrapperType != juce::AudioProcessor::wrapperType_Standalone)
        return;
    juce::Component * window = getTopLevelComponent();
    if (window == this)
        return;
    for (juce::Component * child : window->getChildren())
    {
        if (juce::TextButton * button = dynamic_cast<juce::TextButton *>(child))
        {
            juce::NamedValueSet &buttonProperties = button->getProperties();
            if (!buttonProperties.contains("sourceText"))
                buttonProperties.set("sourceText", button->getButtonText());
            if (buttonProperties["sourceText"].toString() == "Options")
                button->setButtonText(PluginTranslator::translate("PluginJuce", "Options"));
        }
    }
}

juce::String PluginEditor::translateError(const juce::String &error)
{
    for (const char * text : ERRORS)
        if (error == text)
            return tr(text);
    if (error == "too many soundfonts are still playing, try again in a moment" || error == "file not found")
        return tr(error.toRawUTF8());

    // "cannot open the file <path>" (sfz), "invalid <chunk> index" (sf2)
    const juce::String cannotOpen = "cannot open the file ";
    if (error.startsWith(cannotOpen))
        return PluginTranslator::arg(tr("cannot open the file %1"), error.substring(cannotOpen.length()));
    if (error.startsWith("invalid ") && error.endsWith(" index"))
        return PluginTranslator::arg(tr("invalid %1 index"), error.substring(8, error.length() - 6));
    return error;
}

void PluginEditor::refresh()
{
    PluginEngine &engine = _processor.getEngine();

    // Soundfont: name, then loading, error or file
    juce::File file = _processor.getSoundfontFile();
    juce::String name = juce::String::fromUTF8(engine.getSoundfontInfo("INAM").c_str()).trim();
    if (!engine.hasSoundfont())
        name = file == juce::File() ? tr("No soundfont") : file.getFileName();
    else if (name.isEmpty())
        name = file.getFileNameWithoutExtension();
    _soundfontLabel.setText(name, juce::dontSendNotification);

    juce::String error = _processor.getError();
    if (_processor.isLoading())
    {
        _messageLabel.setText(tr("Loading..."), juce::dontSendNotification);
        _messageLabel.setColour(juce::Label::textColourId, HIGHLIGHT_COLOR);
    }
    else if (error.isNotEmpty())
    {
        _messageLabel.setText(PluginTranslator::arg(tr("Cannot read the soundfont: %1"), translateError(error)) +
                                  (file == juce::File() ? juce::String() : " (" + file.getFullPathName() + ")"),
                              juce::dontSendNotification);
        _messageLabel.setColour(juce::Label::textColourId, ERROR_COLOR);
    }
    else
    {
        _messageLabel.setText(engine.hasSoundfont() ? file.getFullPathName() : tr("Open a soundfont or drop it here"),
                              juce::dontSendNotification);
        _messageLabel.setColour(juce::Label::textColourId, DIM_TEXT_COLOR);
    }
    _soundfontLabel.setTooltip(juce::String::fromUTF8(engine.getSoundfontInfo("ICOP").c_str()));
    updateLoading();

    // Presets played
    _presets = engine.getPresets();
    _isBankLsbUsed = false;
    for (const PluginEngine::Preset &preset : _presets)
        _isBankLsbUsed = _isBankLsbUsed || preset.program / 128 > 0xFF;
    PluginEngine::Mode mode = engine.getMode();
    bool isOnePreset = (mode != PluginEngine::MODE_CHANNELS);
    _onePresetButton.setToggleState(mode == PluginEngine::MODE_ONE_PRESET, juce::dontSendNotification);
    _channelsButton.setToggleState(mode == PluginEngine::MODE_CHANNELS, juce::dontSendNotification);
    _mpeButton.setToggleState(mode == PluginEngine::MODE_MPE, juce::dontSendNotification);
    _presetList->setVisible(isOnePreset);
    _channelViewport.setVisible(!isOnePreset);
    _presetList->setPresets(_presets, engine.getProgram());
    for (int channel = 0; channel < 16; channel++)
    {
        ChannelRow * row = _channelRows[static_cast<size_t>(channel)].get();
        row->setPresets(*this, _presets, engine.getChannelProgram(channel));
        row->update(*this, engine.getPlayedProgram(channel), engine.getChannelActivity(channel));
    }

    // Note, filter of the soundfont
    updatePlayMode();
    updateTuning();
    updateVelocityToFilter();
}

void PluginEditor::updateLoading()
{
    // Spinner in front of the name while the soundfont is read, then its samples (the notes of the samples not read
    // yet being silent)
    float ratio = _processor.getLoadedRatio();
    bool isLoading = _processor.isLoading() || ratio < 1.0f;
    if (isLoading)
        _loadingSpinner->setTooltip(ratio < 1.0f ?
                                        PluginTranslator::arg(tr("Loading the sounds: %1 %"),
                                                              juce::String(static_cast<int>(100.0f * ratio))) + "\n" +
                                            tr("Some sounds may be missing until the loading is complete.") :
                                        tr("Loading..."));
    if (_loadingSpinner->isVisible() != isLoading)
    {
        _loadingSpinner->setVisible(isLoading);
        resized();
    }
}

void PluginEditor::setMode(PluginEngine::Mode mode)
{
    _processor.getEngine().setMode(mode);
    refresh();
}

void PluginEditor::updatePlayMode()
{
    // Each note has its own channel with the MPE: always polyphonic
    bool isMpe = _processor.getEngine().getMode() == PluginEngine::MODE_MPE;
    _playModeBox.setEnabled(!isMpe);
    _glideSlider->setEnabled(!isMpe);

    // Glide of the legato on the right side of the list, which takes the whole row otherwise
    bool isLegato = PluginProcessor::isLegatoPlayMode(_playModeBox.getSelectedItemIndex());
    if (isLegato != _glideSlider->isVisible())
    {
        _glideSlider->setVisible(isLegato);
        if (getWidth() > 0) // Not while the editor is created
            resized();
    }
}

void PluginEditor::updateVelocityToFilter()
{
    // Automatic: the graph shows what is applied to the soundfont
    int type = _velocityToFilterBox.getSelectedId() - 1;
    _velocityToFilterGraph->setValue(type == VEL_TO_FILTER_AUTO ? _processor.getEngine().getVelToFilterType() : type);
}

void PluginEditor::updateVelocityCurve()
{
    double curve = _velocityCurveSlider.getValue();
    _velocityCurveGraph->setValue(juce::roundToInt(curve));

    // Same tooltip for the label, the slider and the graph, with the current value
    juce::String tooltip = tr("Velocity curve: linear in the middle, concave to the left (softer velocity), "
                              "convex to the right (velocity rising quickly)") +
                           "\n" + juce::String::charToString(TOOLTIP_VALUE_MARK) +
                           PluginTranslator::arg(tr("Current value: %1"), _velocityCurveSlider.getTextFromValue(curve));
    for (juce::SettableTooltipClient * client : std::initializer_list<juce::SettableTooltipClient *> {
             &_velocityCurveLabel, &_velocityCurveSlider, _velocityCurveGraph.get() })
        client->setTooltip(tooltip);
}

void PluginEditor::updateEnvelope()
{
    // Values read from the parameters: their raw values are updated after the attachments (the listeners of a parameter
    // being called in the reverse order of their addition), the attachment of the mode calling this function
    juce::AudioProcessorValueTreeState &parameters = _processor.getParameterState();
    auto getValue = [&parameters](const char * id) {
        juce::RangedAudioParameter * parameter = parameters.getParameter(id);
        return parameter->convertFrom0to1(parameter->getValue());
    };

    // Mode, the knobs shown being the ones of the mode
    bool isFixed = juce::roundToInt(getValue("envelopeMode")) == 1;
    for (int mode = 0; mode < 2; mode++)
        _envelopeModeButtons[mode].setToggleState(mode == (isFixed ? 1 : 0), juce::dontSendNotification);
    if (isFixed != _isEnvelopeFixed)
    {
        _isEnvelopeFixed = isFixed;
        updateGroups();
    }

    // Graph of the values of the mode
    float values[ENVELOPE_STAGE_COUNT];
    for (int stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
        values[stage] = getValue(ENVELOPE_PARAMETER_IDS[(isFixed ? ENVELOPE_STAGE_COUNT : 0) + stage]);
    _envelopeGraph->setValues(isFixed, values);
    _envelopeGraph->setTooltip(isFixed ? tr("Envelope played, the parts keeping the soundfont being drawn with dashes (as "
                                            "an example). The durations are compressed.") :
                                         tr("Envelope played (in color) and an example of envelope of the soundfont "
                                            "(dashes). The durations are compressed."));
}

int PluginEditor::getEnvelopeModeButtonWidth(int mode)
{
    // As wide as its text, at least
    juce::TextButton &button = _envelopeModeButtons[mode];
    return juce::jmax(48, juce::GlyphArrangement::getStringWidthInt(getLookAndFeel().getTextButtonFont(button, 20),
                                                                     button.getButtonText()) + 16);
}

int PluginEditor::getPlayModeBoxWidth()
{
    // Longest play mode, and the arrow
    juce::Font font = getLookAndFeel().getComboBoxFont(_playModeBox);
    int width = 0;
    for (int item = 0; item < _playModeBox.getNumItems(); item++)
        width = juce::jmax(width, juce::GlyphArrangement::getStringWidthInt(font, _playModeBox.getItemText(item)));
    return width + 36;
}

int PluginEditor::getGlideTextWidth()
{
    // Longest text of the glide: "Off" or a duration (default font of the text box of a slider)
    juce::Font font(juce::FontOptions(15.0f));
    int width = 0;
    for (float milliseconds : { 0.0f, 888.0f, 4888.0f })
        width = juce::jmax(width, juce::GlyphArrangement::getStringWidthInt(
                                      font, PluginProcessor::getGlideTimeText(milliseconds)));
    return width + 10;
}

void PluginEditor::changeListenerCallback(juce::ChangeBroadcaster *)
{
    refresh();
}

void PluginEditor::timerCallback()
{
    // Language changed (possibly by another instance)
    if (PluginTranslator::getLanguageVersion() != _languageVersion)
        updateTexts();

    // Switches, temperament and tonality possibly changed by the host
    updateGroups();
    updateTuning();

    updateLoading();

    PluginEngine &engine = _processor.getEngine();
    juce::String load(juce::roundToInt(100.0f * engine.getLoad()));
    _statusLabel.setText(PluginTranslator::arg(tr("Voices: %1"), juce::String(engine.getVoiceCount())) + "    " +
                             PluginTranslator::arg(tr("CPU: %1 %"), load), juce::dontSendNotification);
    if (_channelViewport.isVisible())
        for (int channel = 0; channel < 16; channel++)
            _channelRows[static_cast<size_t>(channel)]->update(*this, engine.getPlayedProgram(channel),
                                                              engine.getChannelActivity(channel));
}

/// Soundfont

// Linux: the native file dialog is another program (zenity or kdialog) started with the environment of the host. Some
// hosts (Ardour of ardour.org, AppImage of Qtractor) set LD_LIBRARY_PATH to their own libraries, with which this program
// stops before displaying anything.
static bool isNativeFileDialogAvailable()
{
#if JUCE_LINUX
    return juce::SystemStats::getEnvironmentVariable("LD_LIBRARY_PATH", {}).isEmpty();
#else
    return true;
#endif
}

void PluginEditor::openFile()
{
    juce::File file = _processor.getSoundfontFile();
    juce::File directory = file.getParentDirectory().isDirectory() ? file.getParentDirectory() :
                               juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    bool isNative = isNativeFileDialogAvailable(); // Otherwise file browser of JUCE, inside the window
    _fileChooser.reset(new juce::FileChooser(tr("Open a soundfont"), directory, "*.sf2;*.sf3;*.sfz;*.dls", isNative,
                                             false, isNative ? nullptr : this));
    _fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this](const juce::FileChooser &chooser) {
        juce::File chosen = chooser.getResult();
        if (chosen.existsAsFile())
            _processor.loadSoundfont(chosen);
    });

    // File browser of JUCE: kept inside the window, which can be smaller, with the colors of the plugin (JUCE reads the
    // default ones, the browser being created before being in the window)
    for (juce::Component * child : getChildren())
    {
        if (juce::FileChooserDialogBox * browser = dynamic_cast<juce::FileChooserDialogBox *>(child))
        {
            browser->setBounds(browser->getBounds().constrainedWithin(getLocalBounds().reduced(8)));
            browser->setBackgroundColour(HEADER_COLOR);
            browser->sendLookAndFeelChange();
        }
    }
}

void PluginEditor::showRecentFiles()
{
    juce::PopupMenu menu;
    juce::StringArray files = _processor.getRecentFiles();
    if (files.isEmpty())
        menu.addItem(-1, tr("No recent soundfont"), false);
    for (int i = 0; i < files.size(); i++)
        menu.addItem(i + 1, juce::File(files[i]).getFileName() + "   (" + juce::File(files[i]).getParentDirectory().getFullPathName() + ")");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&_recentButton), [this, files](int result) {
        if (result > 0 && result <= files.size())
            _processor.loadSoundfont(juce::File(files[result - 1]));
    });
}

bool PluginEditor::isInterestedInFileDrag(const juce::StringArray &files)
{
    for (const juce::String &file : files)
        if (isSoundfontFile(file))
            return true;
    return false;
}

void PluginEditor::fileDragEnter(const juce::StringArray &, int, int)
{
    _isDragging = true;
    repaint();
}

void PluginEditor::fileDragExit(const juce::StringArray &)
{
    _isDragging = false;
    repaint();
}

void PluginEditor::filesDropped(const juce::StringArray &files, int, int)
{
    _isDragging = false;
    repaint();
    for (const juce::String &file : files)
    {
        if (isSoundfontFile(file))
        {
            _processor.loadSoundfont(juce::File(file));
            break;
        }
    }
}

/// Settings

void PluginEditor::showSettings()
{
    juce::PopupMenu polyphonyMenu;
    for (int polyphony : POLYPHONIES)
        polyphonyMenu.addItem(polyphony, PluginTranslator::arg(tr("%1 voices"), juce::String(polyphony)), true,
                              _processor.getPolyphony() == polyphony);

    juce::PopupMenu channelMenu;
    for (int channel = 1; channel <= 16; channel++)
        channelMenu.addItem(MENU_CHANNEL + channel, PluginTranslator::arg(tr("Channel %1"), juce::String(channel)),
                            true, _keyboard.getMidiChannel() == channel);

    // Languages in their own names, the language of the system being the default one
    std::vector<PluginTranslator::Language> languages = PluginTranslator::getLanguages();
    juce::String languageSetting = PluginTranslator::getLanguageSetting();
    juce::PopupMenu languageMenu;
    languageMenu.addItem(MENU_SYSTEM_LANGUAGE, tr("System language"), true, languageSetting.isEmpty());
    languageMenu.addSeparator();
    for (size_t i = 0; i < languages.size(); i++)
        languageMenu.addItem(MENU_LANGUAGE + static_cast<int>(i), languages[i].name, true,
                             languages[i].code == languageSetting);

    juce::PopupMenu menu;
    menu.addSubMenu(tr("Polyphony"), polyphonyMenu);
    menu.addSubMenu(tr("Keyboard"), channelMenu);
    menu.addSubMenu(tr("Language"), languageMenu);
    menu.addSeparator();
    menu.addItem(MENU_FIXED_LATENCY, tr("Fixed latency (notes played at their exact position)"), true,
                 _processor.hasFixedLatency());
    menu.addItem(MENU_CLIPPING, tr("Clipping to [-1; 1]"), true, _processor.isClipping());
    menu.addSeparator();
    // An sfz file is not stored: its samples are other files
    bool isSfz = _processor.getSoundfontFile().hasFileExtension("sfz");
    menu.addItem(MENU_STORE_SOUNDFONT,
                 isSfz ? tr("Store the soundfont in the project (not possible with an sfz file)") :
                         tr("Store the soundfont in the project"),
                 !isSfz, _processor.isSoundfontStored() && !isSfz);
    // The standalone application of JUCE only plays the main output (AudioProcessorPlayer), the other ones being
    // disabled: all is mixed in the main output
    bool isStandalone = _processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
    menu.addItem(MENU_MULTIPLE_OUTPUTS,
                 isStandalone ? tr("Channels and effects on their own outputs (not possible in the standalone "
                                   "application)") :
                                tr("Channels and effects on their own outputs"),
                 !isStandalone, _processor.hasMultipleOutputs() && !isStandalone);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&_settingsButton), [this, languages](int result) {
        if (result == MENU_STORE_SOUNDFONT)
            _processor.setSoundfontStored(!_processor.isSoundfontStored());
        else if (result == MENU_MULTIPLE_OUTPUTS)
            _processor.setMultipleOutputs(!_processor.hasMultipleOutputs());
        else if (result == MENU_FIXED_LATENCY)
            _processor.setFixedLatency(!_processor.hasFixedLatency());
        else if (result == MENU_CLIPPING)
            _processor.setClipping(!_processor.isClipping());
        else if (result == MENU_SYSTEM_LANGUAGE ||
                 (result >= MENU_LANGUAGE && result < MENU_LANGUAGE + static_cast<int>(languages.size())))
        {
            // Texts in the language chosen at once (the other instances follow with their timer)
            PluginTranslator::setLanguageSetting(result == MENU_SYSTEM_LANGUAGE ? juce::String() :
                                                     languages[static_cast<size_t>(result - MENU_LANGUAGE)].code);
            updateTexts();
        }
        else if (result > MENU_CHANNEL && result <= MENU_CHANNEL + 16)
        {
            _keyboard.setMidiChannel(result - MENU_CHANNEL);
            _keyboard.setMidiChannelsToDisplay(1 << (result - MENU_CHANNEL - 1));
        }
        else if (result > 0 && result <= 4096)
            _processor.setPolyphony(result);
    });
}

/// Drawing

void PluginEditor::paint(juce::Graphics &g)
{
    g.fillAll(WINDOW_COLOR);
    g.setColour(HEADER_COLOR);
    g.fillRect(0, 0, getWidth(), 60);
    if (_logo.isValid())
        g.drawImage(_logo, juce::Rectangle<float>(12.0f, 8.0f, 44.0f, 44.0f), juce::RectanglePlacement::centred);

    // Groups of parameters: the title is at the top, or beside the switch if there is one (elided if the room is missing)
    auto drawGroup = [&g](juce::Rectangle<int> area, juce::Rectangle<int> titleArea, const juce::String &title) {
        g.setColour(HEADER_COLOR);
        g.fillRoundedRectangle(area.toFloat(), 6.0f);
        g.setColour(DIM_TEXT_COLOR);
        g.setFont(getTitleFont());
        g.drawText(title, titleArea, juce::Justification::centredLeft, true);
    };
    drawGroup(_tuningArea, _tuningArea.withHeight(22).reduced(10, 0), tr("Note"));
    drawGroup(_velocityArea, _velocityArea.withHeight(22).reduced(10, 0), tr("Velocity"));
    for (int group = 0; group < GROUP_COUNT; group++)
    {
        const juce::Rectangle<int> &area = _groupAreas[group];
        bool hasModes = (group == GROUP_ENVELOPE && _isGroupExpanded[group]);
        int left = area.getX() + 10;
        int right = (hasModes ? _envelopeModeButtons[0].getX() : _switches[group]->getX()) - 4;
        drawGroup(area, juce::Rectangle<int>(left, _switches[group]->getY() - 3, right - left, 22),
                  getGroupTitle(group));
    }
}

void PluginEditor::paintOverChildren(juce::Graphics &g)
{
    if (_isDragging)
    {
        g.setColour(HIGHLIGHT_COLOR.withAlpha(0.15f));
        g.fillRect(getLocalBounds());
        g.setColour(HIGHLIGHT_COLOR);
        g.drawRect(getLocalBounds(), 3);
    }
}

void PluginEditor::resized()
{
    juce::Rectangle<int> area = getLocalBounds();

    // Header: logo, soundfont, gain and buttons
    // The buttons are as wide as their text, at least (translations)
    auto buttonWidth = [](juce::TextButton &button, int minimumWidth) {
        return juce::jmax(minimumWidth, button.getBestWidthForHeight(28));
    };
    juce::Rectangle<int> header = area.removeFromTop(60).reduced(8, 8);
    header.removeFromLeft(56);
    _recentButton.setBounds(header.removeFromRight(28).withSizeKeepingCentre(28, 28));
    int openWidth = buttonWidth(_openButton, 90);
    _openButton.setBounds(header.removeFromRight(openWidth).withSizeKeepingCentre(openWidth, 28));
    header.removeFromRight(8);
    Knob * gain = _knobs[0].get();
    gain->slider.setBounds(header.removeFromRight(44 + 64));
    gain->label.setBounds(header.removeFromRight(getLabelWidth(gain->label)));
    header.removeFromRight(12);
    juce::Rectangle<int> nameArea = header.removeFromTop(24);
    if (_loadingSpinner->isVisible())
        _loadingSpinner->setBounds(nameArea.removeFromLeft(20));
    _soundfontLabel.setBounds(nameArea);
    _messageLabel.setBounds(header);

    // Footer: what is played, version and buttons, then the keyboard
    juce::Rectangle<int> footer = area.removeFromBottom(36).reduced(8, 4);
    footer.removeFromRight(10); // Corner for resizing the window
    _settingsButton.setBounds(footer.removeFromRight(buttonWidth(_settingsButton, 90)));
    footer.removeFromRight(6);
    _panicButton.setBounds(footer.removeFromRight(buttonWidth(_panicButton, 80)));
    footer.removeFromRight(6);
    _versionLabel.setBounds(footer.removeFromRight(getLabelWidth(_versionLabel)));
    _statusLabel.setBounds(footer);
    _keyboard.setBounds(area.removeFromBottom(90).reduced(8, 2));

    // Presets on the left, groups on the right from the bottom: rows of the groups with a switch, then the tuning and
    // the velocity side by side in the room left
    RightWidths widths = getRightWidths();
    juce::Rectangle<int> body = area.reduced(8, 8);
    juce::Rectangle<int> left = body.removeFromLeft(juce::jmax(PRESETS_MINIMUM_WIDTH,
                                                               body.getWidth() - 10 - widths.column));
    body.removeFromLeft(10);
    int knobWidth = (body.getWidth() - GROUP_SPACING - 24) / 7; // Effects side by side: 7 knobs of the same width
    auto layoutColumn = [this](juce::Rectangle<int> columnArea, const std::vector<SwitchedGroup> &groups) {
        // Groups at the top of the column, 3 groups (beside an effect) being higher to fill it
        for (size_t i = 0; i < groups.size(); i++)
        {
            int remaining = static_cast<int>(groups.size() - i);
            _groupAreas[groups[i]] = columnArea.removeFromTop(
                groups.size() < 3 ? getGroupHeight(groups[i]) :
                                    (columnArea.getHeight() - (remaining - 1) * GROUP_SPACING) / remaining);
            columnArea.removeFromTop(GROUP_SPACING);
        }
    };
    std::vector<GroupRow> groupRows = getGroupRows();
    for (auto groupRow = groupRows.rbegin(); groupRow != groupRows.rend(); ++groupRow)
    {
        juce::Rectangle<int> rowArea = body.removeFromBottom(getRowHeight(*groupRow));
        body.removeFromBottom(GROUP_SPACING);

        // Two columns: as wide as the reverb (4 knobs) and the chorus (3 knobs)
        // Three columns: same width, the first one being wider if its title is long (temperaments and scales)
        int columnWidth = rowArea.getWidth();
        if (groupRow->size() == 2)
            columnWidth = 4 * knobWidth + 12;
        else if (groupRow->size() == 3)
            columnWidth = juce::jmax((rowArea.getWidth() - 2 * GROUP_SPACING) / 3,
                                     10 + getGroupTitleWidth(groupRow->front().front()) + 12 + 42);
        for (size_t column = 0; column < groupRow->size(); column++)
        {
            if (column > 0)
            {
                int remaining = static_cast<int>(groupRow->size() - column);
                columnWidth = (rowArea.getWidth() - (remaining - 1) * GROUP_SPACING) / remaining;
            }
            layoutColumn(rowArea.removeFromLeft(columnWidth), (*groupRow)[column]);
            rowArea.removeFromLeft(GROUP_SPACING);
        }
    }
    _tuningArea = body.removeFromLeft(widths.tuning);
    body.removeFromLeft(GROUP_SPACING);
    _velocityArea = body;

    // Switches on the right side of the titles (in the middle of a collapsed group, which can be higher than its title)
    for (int group = 0; group < GROUP_COUNT; group++)
    {
        const juce::Rectangle<int> &groupArea = _groupAreas[group];
        int margin = _isGroupExpanded[group] ? 0 : juce::jmax(0, groupArea.getHeight() - COLLAPSED_GROUP_HEIGHT) / 2;
        _switches[group]->setBounds(groupArea.getRight() - 42, groupArea.getY() + margin + 3, 34, 20);
    }

    // Note: play mode (with the glide on its right in legato), reference pitch (note narrower than the frequency),
    // then the transposition
    int labelWidth = juce::jmax(getLabelWidth(_referencePitchLabel), getLabelWidth(_transpositionLabel));
    juce::Rectangle<int> tuning = _tuningArea.reduced(10, 0).withTrimmedTop(4 + GROUP_TITLE_HEIGHT + CONTENT_MARGIN);
    juce::Rectangle<int> row = tuning.removeFromTop(TUNING_ROW_HEIGHT);
    if (_glideSlider->isVisible())
    {
        _playModeBox.setBounds(row.removeFromLeft(juce::jmin(getPlayModeBoxWidth(),
                                                             row.getWidth() - 8 - GLIDE_BAR_MARGIN - getGlideTextWidth())));
        row.removeFromLeft(8);
        _glideSlider->setBounds(row);
    }
    else
        _playModeBox.setBounds(row);
    tuning.removeFromTop(TUNING_ROW_SPACING);
    row = tuning.removeFromTop(TUNING_ROW_HEIGHT);
    _referencePitchLabel.setBounds(row.removeFromLeft(labelWidth));
    int noteWidth = juce::jmin(70, (row.getWidth() - 16) * 2 / 5);
    _referencePitchKeyBox.setBounds(row.removeFromLeft(noteWidth));
    _equalLabel.setBounds(row.removeFromLeft(16));
    _referencePitchSlider->setBounds(row);
    _referencePitchSlider->setTextBoxStyle(juce::Slider::TextBoxLeft, false, juce::jmax(40, row.getWidth() - 32),
                                          TUNING_ROW_HEIGHT);
    tuning.removeFromTop(TUNING_ROW_SPACING);
    row = tuning.removeFromTop(TUNING_ROW_HEIGHT);
    _transpositionLabel.setBounds(row.removeFromLeft(labelWidth));
    _transpositionBox.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), 64)));

    // Temperaments and scales: temperament, then tonality and the option of the notes not used on the left, the 12
    // notes on the right
    juce::Rectangle<int> temperaments = _groupAreas[GROUP_TEMPERAMENTS].reduced(10, 0)
                                            .withTrimmedTop(4 + GROUP_TITLE_HEIGHT + CONTENT_MARGIN)
                                            .withHeight(TEMPERAMENT_KEYBOARD_HEIGHT);
    _temperamentKeyboard->setBounds(temperaments.removeFromRight(_temperamentKeyboard->getIdealWidth()));
    temperaments.removeFromRight(12);
    _temperamentBox.setBounds(temperaments.removeFromTop(TUNING_ROW_HEIGHT));
    temperaments.removeFromTop(TUNING_ROW_SPACING);
    row = temperaments.removeFromTop(TUNING_ROW_HEIGHT);
    _tonalityLabel.setBounds(row.removeFromLeft(getLabelWidth(_tonalityLabel)));
    _temperamentKeyBox.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), 60)));
    row.removeFromLeft(8);
    _playUnusedNotesButton.setBounds(row.removeFromRight(
        juce::jmin(row.getWidth(), LookAndFeel::getToggleButtonWidth(_playUnusedNotesButton))));

    // Envelope: mode on the left side of the switch, knobs aligned with the ones of the reverb, then the graph (aligned
    // with the chorus)
    const juce::Rectangle<int> &envelopeArea = _groupAreas[GROUP_ENVELOPE];
    juce::Rectangle<int> envelopeModes(envelopeArea.getX(), envelopeArea.getY() + 3, envelopeArea.getWidth() - 48, 20);
    for (int mode = 1; mode >= 0; mode--)
        _envelopeModeButtons[mode].setBounds(envelopeModes.removeFromRight(getEnvelopeModeButtonWidth(mode)));
    juce::Rectangle<int> envelope = envelopeArea.reduced(6, 4);
    envelope.removeFromTop(GROUP_TITLE_HEIGHT + CONTENT_MARGIN);
    for (size_t stage = 0; stage < ENVELOPE_STAGE_COUNT; stage++)
    {
        juce::Rectangle<int> cell = envelope.removeFromLeft(knobWidth);
        for (size_t knob : { FIRST_ENVELOPE_KNOB + stage, FIRST_ENVELOPE_KNOB + ENVELOPE_STAGE_COUNT + stage })
        {
            juce::Rectangle<int> knobCell = cell;
            _knobs[knob]->label.setBounds(knobCell.removeFromBottom(16));
            _knobs[knob]->slider.setBounds(knobCell.reduced(2, 0));
        }
    }
    envelope.removeFromLeft(12 + GROUP_SPACING);
    _envelopeGraph->setBounds(envelope.withTrimmedRight(4).withTrimmedBottom(2));

    // Presets
    juce::Rectangle<int> modes = left.removeFromTop(28);
    int modeWidth = modes.getWidth();
    _onePresetButton.setBounds(modes.removeFromLeft(modeWidth * 2 / 5));
    _channelsButton.setBounds(modes.removeFromLeft(modeWidth * 2 / 5));
    _mpeButton.setBounds(modes);
    _onePresetButton.setConnectedEdges(juce::Button::ConnectedOnRight);
    _channelsButton.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    _mpeButton.setConnectedEdges(juce::Button::ConnectedOnLeft);
    left.removeFromTop(6);
    _presetList->setBounds(left);
    _channelViewport.setBounds(left);
    int rowWidth = left.getWidth() - _channelViewport.getScrollBarThickness();
    _channelContainer.setSize(rowWidth, 16 * 28);
    for (int channel = 0; channel < 16; channel++)
        _channelRows[static_cast<size_t>(channel)]->setBounds(0, channel * 28, rowWidth, 28);

    // Velocity: two columns (curve, then filter), each one with its label, its graph and its control
    juce::Rectangle<int> velocity = _velocityArea.reduced(6, 4);
    velocity.removeFromTop(GROUP_TITLE_HEIGHT);
    juce::Rectangle<int> velocityColumns[2] = {
        velocity.removeFromLeft(velocity.getWidth() * widths.velocityCurve / (widths.velocityCurve + widths.velocityFilter)),
        velocity };
    juce::Label * velocityLabels[2] = { &_velocityCurveLabel, &_velocityToFilterLabel };
    juce::Component * velocityControls[2] = { &_velocityCurveSlider, &_velocityToFilterBox };
    VelocityGraph * velocityGraphs[2] = { _velocityCurveGraph.get(), _velocityToFilterGraph.get() };
    for (int i = 0; i < 2; i++)
    {
        juce::Rectangle<int> column = velocityColumns[i].reduced(4, 0);
        juce::Rectangle<int> labelRow = column.removeFromTop(18);
        velocityLabels[i]->setBounds(labelRow.removeFromLeft(juce::jmin(labelRow.getWidth(),
                                                                        getLabelWidth(*velocityLabels[i]))));
        if (velocityLabels[i] == &_velocityToFilterLabel)
            _velocityToFilterInfo->setBounds(labelRow.removeFromLeft(16));
        velocityControls[i]->setBounds(column.removeFromBottom(TUNING_ROW_HEIGHT));
        column.removeFromBottom(4);
        velocityGraphs[i]->setBounds(column);
    }

    // Effects
    auto layoutKnobs = [this](juce::Rectangle<int> groupArea, size_t first, int count) {
        juce::Rectangle<int> inside = groupArea.reduced(6, 4);
        inside.removeFromTop(GROUP_TITLE_HEIGHT + CONTENT_MARGIN);
        int width = inside.getWidth() / count;
        for (size_t i = first; i < first + static_cast<size_t>(count); i++)
        {
            juce::Rectangle<int> cell = inside.removeFromLeft(width);
            _knobs[i]->label.setBounds(cell.removeFromBottom(16));
            _knobs[i]->slider.setBounds(cell.reduced(2, 0));
        }
    };
    layoutKnobs(_groupAreas[GROUP_REVERB], 1, 4);
    layoutKnobs(_groupAreas[GROUP_CHORUS], FIRST_CHORUS_KNOB, 3);
}

/// Groups that can be collapsed, tuning

int PluginEditor::getGroupHeight(int group) const
{
    // Title, and the content if it is expanded
    if (!_isGroupExpanded[group])
        return COLLAPSED_GROUP_HEIGHT;
    return COLLAPSED_GROUP_HEIGHT + (group == GROUP_TEMPERAMENTS ? TEMPERAMENTS_CONTENT_HEIGHT : EFFECT_CONTENT_HEIGHT);
}

juce::String PluginEditor::getGroupTitle(int group)
{
    switch (group)
    {
    case GROUP_TEMPERAMENTS:
        return tr("Temperaments and scales");
    case GROUP_ENVELOPE:
        return tr("Envelope");
    case GROUP_REVERB:
        return tr("Reverb");
    default:
        return tr("Chorus");
    }
}

int PluginEditor::getGroupTitleWidth(int group)
{
    return juce::GlyphArrangement::getStringWidthInt(getTitleFont(), getGroupTitle(group));
}

std::vector<PluginEditor::GroupRow> PluginEditor::getGroupRows() const
{
    bool hasReverb = _isGroupExpanded[GROUP_REVERB];
    bool hasChorus = _isGroupExpanded[GROUP_CHORUS];
    std::vector<SwitchedGroup> expanded, collapsed; // Temperaments and envelope
    for (SwitchedGroup group : { GROUP_TEMPERAMENTS, GROUP_ENVELOPE })
        (_isGroupExpanded[group] ? expanded : collapsed).push_back(group);

    std::vector<GroupRow> rows;
    if (hasReverb == hasChorus && (hasReverb || collapsed.size() != 1))
    {
        // Effects side by side, below the temperaments and the envelope (side by side if both are collapsed)
        if (expanded.empty())
            rows.push_back({ { GROUP_TEMPERAMENTS }, { GROUP_ENVELOPE } });
        else
        {
            rows.push_back({ { GROUP_TEMPERAMENTS } });
            rows.push_back({ { GROUP_ENVELOPE } });
        }
        rows.push_back({ { GROUP_REVERB }, { GROUP_CHORUS } });
        return rows;
    }

    // Otherwise all the collapsed groups are together on the last row: in a column beside the only effect expanded, or
    // side by side
    for (SwitchedGroup group : expanded)
        rows.push_back({ { group } });
    if (!hasReverb)
        collapsed.push_back(GROUP_REVERB);
    if (!hasChorus)
        collapsed.push_back(GROUP_CHORUS);
    if (hasReverb)
        rows.push_back({ { GROUP_REVERB }, collapsed });
    else if (hasChorus)
        rows.push_back({ collapsed, { GROUP_CHORUS } });
    else
        rows.push_back({ { collapsed[0] }, { collapsed[1] }, { collapsed[2] } });
    return rows;
}

int PluginEditor::getRowHeight(const GroupRow &row) const
{
    // The highest column
    int rowHeight = 0;
    for (const std::vector<SwitchedGroup> &column : row)
    {
        int columnHeight = (static_cast<int>(column.size()) - 1) * GROUP_SPACING;
        for (SwitchedGroup group : column)
            columnHeight += getGroupHeight(group);
        rowHeight = juce::jmax(rowHeight, columnHeight);
    }
    return rowHeight;
}

int PluginEditor::getRequiredHeight() const
{
    // Tuning and velocity, then the rows of the groups with a switch
    int height = FIXED_HEIGHT + TOP_ROW_HEIGHT;
    for (const GroupRow &row : getGroupRows())
        height += GROUP_SPACING + getRowHeight(row);
    return height;
}

PluginEditor::RightWidths PluginEditor::getRightWidths()
{
    // Tuning: labels, note, "=" and frequency
    RightWidths widths;
    widths.tuning = 20 + juce::jmax(getLabelWidth(_referencePitchLabel), getLabelWidth(_transpositionLabel)) + 50 + 16 + 96;
    widths.tuning = juce::jmax(widths.tuning, 20 + getPlayModeBoxWidth() + 8 + GLIDE_BAR_MARGIN + getGlideTextWidth());

    // Velocity: curve, then the filter (longest item of its list, or its label and its information)
    widths.velocityCurve = juce::jmax(90, getLabelWidth(_velocityCurveLabel));
    juce::Font boxFont = getLookAndFeel().getComboBoxFont(_velocityToFilterBox);
    widths.velocityFilter = getLabelWidth(_velocityToFilterLabel) + 16;
    for (int item = 0; item < _velocityToFilterBox.getNumItems(); item++)
        widths.velocityFilter = juce::jmax(widths.velocityFilter, juce::GlyphArrangement::getStringWidthInt(
                                                                      boxFont, _velocityToFilterBox.getItemText(item)) + 40);

    // Widest row: tuning and velocity, temperaments and scales, title of the envelope with its modes, effects side by
    // side (as wide as the knobs and the graph of the envelope)
    int topRow = widths.tuning + GROUP_SPACING + 20 + widths.velocityCurve + widths.velocityFilter;
    int temperaments = 20 + _temperamentKeyboard->getIdealWidth() + 12 +
                       juce::jmax(160, getLabelWidth(_tonalityLabel) + 60 + 8 +
                                           LookAndFeel::getToggleButtonWidth(_playUnusedNotesButton));
    int envelopeTitle = 10 + getGroupTitleWidth(GROUP_ENVELOPE) + 16 + getEnvelopeModeButtonWidth(0) +
                        getEnvelopeModeButtonWidth(1) + 48;
    int effects = 7 * KNOB_WIDTH + 24 + GROUP_SPACING;
    widths.column = juce::jmax(topRow, temperaments, envelopeTitle, effects);
    return widths;
}

void PluginEditor::updateResizeLimits()
{
    setResizeLimits(getRightWidths().column + PRESETS_MINIMUM_WIDTH + 26, getRequiredHeight(), MAXIMUM_WIDTH,
                    juce::jmax(MAXIMUM_HEIGHT, getRequiredHeight()));
}

void PluginEditor::updateGroups()
{
    // Groups expanded if they are switched on (by the interface or by the host), the window growing or shrinking by
    // the height of their content so that the other parts keep their sizes
    int previousRequiredHeight = getRequiredHeight();
    bool hasChanged = false;
    for (int group = 0; group < GROUP_COUNT; group++)
    {
        bool isExpanded = _processor.getParameterState().getRawParameterValue(SWITCH_IDS[group])->load() > 0.5f;
        hasChanged = hasChanged || isExpanded != _isGroupExpanded[group];
        _isGroupExpanded[group] = isExpanded;
    }
    for (juce::Component * component : std::initializer_list<juce::Component *> {
             &_temperamentBox, &_tonalityLabel, &_temperamentKeyBox, &_playUnusedNotesButton, _temperamentKeyboard.get() })
        component->setVisible(_isGroupExpanded[GROUP_TEMPERAMENTS]);
    for (size_t knob = 1; knob < _knobs.size(); knob++)
    {
        // Knobs of the envelope: the ones of its mode
        bool isVisible;
        if (knob >= FIRST_ENVELOPE_KNOB)
            isVisible = _isGroupExpanded[GROUP_ENVELOPE] &&
                        (knob >= FIRST_ENVELOPE_KNOB + ENVELOPE_STAGE_COUNT) == _isEnvelopeFixed;
        else
            isVisible = _isGroupExpanded[knob < FIRST_CHORUS_KNOB ? GROUP_REVERB : GROUP_CHORUS];
        _knobs[knob]->slider.setVisible(isVisible);
        _knobs[knob]->label.setVisible(isVisible);
    }
    for (juce::Component * component : std::initializer_list<juce::Component *> {
             &_envelopeModeButtons[0], &_envelopeModeButtons[1], _envelopeGraph.get() })
        component->setVisible(_isGroupExpanded[GROUP_ENVELOPE]);

    if (!hasChanged)
        return;
    int delta = getRequiredHeight() - previousRequiredHeight;
    int height = getHeight() + delta;
    if (delta > 0)
    {
        setSize(getWidth(), height);
        updateResizeLimits();
    }
    else
    {
        updateResizeLimits();
        setSize(getWidth(), height);
    }
    resized(); // Also if the size did not change
    repaint();
}

void PluginEditor::updateTuning()
{
    // Temperament shown from C to B, the tonality being grayed for the equal temperament
    juce::AudioProcessorValueTreeState &parameters = _processor.getParameterState();
    int temperament = juce::jlimit(0, PluginProcessor::getCustomTemperamentIndex(),
                                   juce::roundToInt(parameters.getRawParameterValue("temperament")->load()));
    int tonality = juce::jlimit(0, 11, juce::roundToInt(parameters.getRawParameterValue("temperamentKey")->load()));
    bool isTonalityUsed = (temperament != 0);
    float fineTunes[12];
    bool used[12];
    _processor.getTemperament(temperament, tonality, fineTunes, used);
    _temperamentKeyboard->setTemperament(fineTunes, used, isTonalityUsed ? tonality : -1);
    _tonalityLabel.setEnabled(isTonalityUsed);
    _temperamentKeyBox.setEnabled(isTonalityUsed);
    _playUnusedNotesButton.setToggleState(_processor.playsUnusedNotes(), juce::dontSendNotification);

    // Note of the reference pitch, with its frequency
    int referencePitchKey = _processor.getReferencePitchKey();
    _temperamentKeyboard->setReferencePitchKey(referencePitchKey);
    if (_referencePitchKeyBox.getSelectedId() != referencePitchKey + 1)
    {
        _referencePitchKeyBox.setSelectedId(referencePitchKey + 1, juce::dontSendNotification);
        _referencePitchSlider->updateText();
    }
}

void PluginEditor::onTemperamentEdited()
{
    // The temperament shown becomes the custom temperament, stored from its tonic
    int tonality = juce::jlimit(0, 11, juce::roundToInt(
                                           _processor.getParameterState().getRawParameterValue("temperamentKey")->load()));
    const float * values = _temperamentKeyboard->getValues();
    const bool * used = _temperamentKeyboard->getUsed();
    float fineTunes[12];
    bool tonicUsed[12];
    for (int i = 0; i < 12; i++)
    {
        fineTunes[i] = values[(i + tonality) % 12];
        tonicUsed[i] = used[(i + tonality) % 12];
    }
    _processor.setCustomTemperament(fineTunes, tonicUsed);
    if (_temperamentBox.getSelectedId() != PluginProcessor::getCustomTemperamentIndex() + 1)
        _temperamentAttachment->setValueAsCompleteGesture(static_cast<float>(PluginProcessor::getCustomTemperamentIndex()));
    updateTuning();
}
