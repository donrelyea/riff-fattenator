#pragma once

#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/Components.h"
#include <juce_gui_extra/juce_gui_extra.h>

class RiffFattenatorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RiffFattenatorEditor (RiffFattenatorProcessor&);
    ~RiffFattenatorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPresetMenu();
    void refreshPresetBox();
    void stepPreset (int delta);
    void savePresetClicked();
    void loadPresetClicked();

    RiffFattenatorProcessor& processor;
    RFLookAndFeel lookAndFeel;

    juce::Label brand, vendor;
    juce::ComboBox presetBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton savePreset { "SAVE" }, loadPreset { "LOAD" };
    juce::Slider mixKnob;
    juce::Label mixLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt;

    VuMeter inputMeter, outputMeter;
    juce::Slider inputTrim, outputTrim;
    juce::Label inputTrimLabel, outputTrimLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputTrimAtt, outputTrimAtt;

    std::unique_ptr<PedalPanel> pedals[6];
    EqPanel eqPanel;
    LimiterPanel limiterPanel;

    std::shared_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffFattenatorEditor)
};
