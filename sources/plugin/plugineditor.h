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


#ifndef PLUGINEDITOR_H
#define PLUGINEDITOR_H

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "pluginprocessor.h"
class PluginTemperamentKeyboard;

// Interface of the plugin: the soundfont (open, recent files, drag and drop) and the gain, the presets played (one for
// all channels or one for each channel) on the left, the note (play mode, tuning) and the velocity, the temperaments
// and scales, the envelope and the effects on the right, a keyboard and what is played
class PluginEditor: public juce::AudioProcessorEditor,
                    public juce::FileDragAndDropTarget,
                    private juce::ChangeListener,
                    private juce::Timer
{
    Q_DECLARE_TR_FUNCTIONS(PluginEditor)

public:
    explicit PluginEditor(PluginProcessor &pluginProcessor);
    ~PluginEditor() override;

    void paint(juce::Graphics &g) override;
    void paintOverChildren(juce::Graphics &g) override;
    void resized() override;
    void parentHierarchyChanged() override;

    // FileDragAndDropTarget implementation
    bool isInterestedInFileDrag(const juce::StringArray &files) override;
    void fileDragEnter(const juce::StringArray &files, int x, int y) override;
    void fileDragExit(const juce::StringArray &files) override;
    void filesDropped(const juce::StringArray &files, int x, int y) override;

private:
    class LookAndFeel;
    class PresetList;
    class ChannelRow;
    class VelocityGraph;
    class EnvelopeGraph;
    class SwitchButton;
    class FieldSlider;
    class BarSlider;
    class InfoIcon;
    class LoadingSpinner;
    struct RightWidths;
    struct Knob;

    // Groups with a switch, placed in rows: one or several columns, the groups of a column being one below the other
    enum SwitchedGroup
    {
        GROUP_TEMPERAMENTS,
        GROUP_ENVELOPE,
        GROUP_REVERB,
        GROUP_CHORUS,
        GROUP_COUNT
    };
    typedef std::vector<std::vector<SwitchedGroup>> GroupRow;

    // List whose item is changed by the mouse wheel, one item per notch
    class WheelComboBox: public juce::ComboBox
    {
    public:
        void mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &wheel) override;

    private:
        float _wheelDelta = 0.0f; // Remainder of the movements of a smooth wheel (trackpad)
    };

    // Tooltips hidden by the mouse wheel, except the ones showing a current value: they follow it
    class TooltipWindow: public juce::TooltipWindow
    {
    private:
        void mouseWheelMove(const juce::MouseEvent &event, const juce::MouseWheelDetails &wheel) override;
    };

    void changeListenerCallback(juce::ChangeBroadcaster * source) override;
    void timerCallback() override;
    void updateTexts(); // In the current language
    void fillTemperamentBox(); // Temperaments in the submenus of their categories
    void updateTuning(); // Temperament shown, tonality, note of the reference pitch, temperaments shown or hidden
    void updatePlayMode(); // Glide shown with the legato, play mode enabled except with the MPE
    void updateVelocityToFilter(); // Graph following the choice, or the soundfont if it is automatic
    void updateVelocityCurve(); // Graph and tooltips following the curve
    void updateEnvelope(); // Knobs of the mode (relative or fixed) shown, graph following the values
    int getEnvelopeModeButtonWidth(int mode);
    int getPlayModeBoxWidth(); // Longest play mode
    int getGlideTextWidth(); // Longest text of the glide
    void onTemperamentEdited(); // The fine tunes shown become the custom temperament
    void updateGroups(); // Groups expanded if they are switched on, the window growing or shrinking
    void updateResizeLimits();
    int getGroupHeight(int group) const; // Group with a switch, expanded or not
    static juce::String getGroupTitle(int group);
    static int getGroupTitleWidth(int group);
    std::vector<GroupRow> getGroupRows() const; // The collapsed groups being gathered to save room
    int getRowHeight(const GroupRow &row) const;
    int getRequiredHeight() const; // Height of the window needed by the groups on the right side
    RightWidths getRightWidths(); // Width needed by the groups on the right side (texts in the current language)
    void updateStandaloneTexts();
    void refresh(); // Soundfont, presets and settings
    void updateLoading(); // Spinner shown while the soundfont is read
    void openFile();
    void showRecentFiles();
    void showSettings();
    void setMode(PluginEngine::Mode mode);
    juce::String getPresetText(int program) const; // "bank:number name"
    static juce::String translateError(const juce::String &error);
    Knob * addKnob(const juce::String &parameterId);

    PluginProcessor &_processor;
    std::unique_ptr<LookAndFeel> _lookAndFeel;
    TooltipWindow _tooltipWindow;
    juce::Image _logo;
    int _languageVersion;

    // Soundfont
    std::unique_ptr<LoadingSpinner> _loadingSpinner;
    juce::Label _soundfontLabel;
    juce::Label _messageLabel;
    juce::TextButton _openButton;
    juce::TextButton _recentButton;
    std::unique_ptr<juce::FileChooser> _fileChooser;
    std::vector<PluginEngine::Preset> _presets;
    bool _isBankLsbUsed = false; // By at least one preset
    bool _isDragging;

    // Presets played
    juce::TextButton _onePresetButton;
    juce::TextButton _channelsButton;
    juce::TextButton _mpeButton;
    std::unique_ptr<PresetList> _presetList;
    juce::Viewport _channelViewport;
    juce::Component _channelContainer;
    std::vector<std::unique_ptr<ChannelRow>> _channelRows;

    // Knobs: gain in the header, effects, envelope (relative mode, then fixed mode)
    std::vector<std::unique_ptr<Knob>> _knobs;

    // Groups with a switch at the right side of their title (temperaments and scales, envelope, reverb, chorus),
    // expanded if it is on (the temperament, the envelope or the effect being then applied)
    std::unique_ptr<SwitchButton> _switches[GROUP_COUNT];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> _switchAttachments[GROUP_COUNT];
    bool _isGroupExpanded[GROUP_COUNT];
    juce::Rectangle<int> _groupAreas[GROUP_COUNT];

    // Note: play mode (polyphonic, monophonic or legato with a priority) with the glide of the legato on its right,
    // reference pitch (note = its frequency, the parameter being the frequency of A4) and transposition, then the
    // temperaments and scales (temperament, tonality, fine tunes of the 12 notes, notes not used)
    WheelComboBox _playModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> _playModeAttachment;
    std::unique_ptr<BarSlider> _glideSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> _glideAttachment;
    juce::Label _referencePitchLabel;
    WheelComboBox _referencePitchKeyBox;
    juce::Label _equalLabel;
    std::unique_ptr<FieldSlider> _referencePitchSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> _referencePitchAttachment;
    juce::Label _transpositionLabel;
    WheelComboBox _transpositionBox;
    std::unique_ptr<juce::ParameterAttachment> _transpositionAttachment; // By identifier: highest at the top
    WheelComboBox _temperamentBox;
    std::unique_ptr<juce::ParameterAttachment> _temperamentAttachment; // By identifier: items in submenus
    juce::Label _tonalityLabel;
    WheelComboBox _temperamentKeyBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> _temperamentKeyAttachment;
    juce::ToggleButton _playUnusedNotesButton;
    std::unique_ptr<PluginTemperamentKeyboard> _temperamentKeyboard;
    juce::Rectangle<int> _tuningArea;

    // Envelope: mode (relative or fixed) on the left side of the switch, attack, decay, sustain and release of the mode,
    // graph of the envelope
    juce::TextButton _envelopeModeButtons[2];
    std::unique_ptr<juce::ParameterAttachment> _envelopeModeAttachment;
    bool _isEnvelopeFixed;
    std::unique_ptr<EnvelopeGraph> _envelopeGraph;

    // Velocity: default modulator to the filter cutoff and curve, with their graphs
    juce::Label _velocityToFilterLabel;
    std::unique_ptr<InfoIcon> _velocityToFilterInfo;
    WheelComboBox _velocityToFilterBox;
    std::unique_ptr<VelocityGraph> _velocityToFilterGraph;
    std::unique_ptr<juce::ParameterAttachment> _velocityToFilterAttachment; // By identifier: "Auto" at the top
    juce::Label _velocityCurveLabel;
    juce::Slider _velocityCurveSlider;
    std::unique_ptr<VelocityGraph> _velocityCurveGraph;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> _velocityCurveAttachment;
    juce::Rectangle<int> _velocityArea;

    // Keyboard, what is played and version of Polyphone
    juce::MidiKeyboardComponent _keyboard;
    juce::Label _statusLabel;
    juce::Label _versionLabel;
    juce::TextButton _panicButton;
    juce::TextButton _settingsButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};

#endif // PLUGINEDITOR_H
