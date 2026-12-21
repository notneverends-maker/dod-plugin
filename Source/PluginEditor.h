#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
class GrimLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GrimLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

//==============================================================================
class DodEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DodEditor (DodProcessor&);
    ~DodEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void renderBackground();

    struct Knob
    {
        juce::String id;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };

    DodProcessor& proc;
    GrimLookAndFeel lnf;
    std::vector<Knob> knobs;

    juce::ToggleButton guitarBtn { "GITARR" }, bassBtn { "BAS" };
    juce::ComboBox presetBox, ampBox, cabBox;
    juce::TextButton loadIRBtn { "LADDA IR" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampAtt, cabAtt;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Image background;
    bool lastBassMode = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DodEditor)
};
