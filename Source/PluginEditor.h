#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/RiffLookAndFeel.h"
#include "UI/Widgets.h"

class StompPedal : public juce::Component, private juce::Timer
{
public:
    struct Spec
    {
        juce::String title;
        juce::Colour chassis;
        juce::Colour accent;
        juce::String bypassParam;
        bool invertBypass = true; // footswitch ON => bypass param false
    };

    StompPedal (RiffFattenatorProcessor&, Spec);
    void paint (juce::Graphics&) override;
    void resized() override;

    LabeledKnob& addKnob (const juce::String& label, const juce::String& paramId);
    juce::ComboBox& addChoice (const juce::String& paramId);
    void setGateLedSource (std::function<bool()> src) { gateOpenSrc = std::move (src); }

    juce::Colour getAccent() const { return spec.accent; }

private:
    void timerCallback() override;
    void syncFootswitch();

    RiffFattenatorProcessor& proc;
    Spec spec;
    StatusLed led;
    StatusLed gateLed;
    Footswitch foot;
    juce::Label title;
    juce::OwnedArray<LabeledKnob> knobs;
    std::unique_ptr<juce::ComboBox> choice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> choiceAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::function<bool()> gateOpenSrc;
};

class RiffFattenatorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RiffFattenatorEditor (RiffFattenatorProcessor&);
    ~RiffFattenatorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPresetBox();
    void applyPresetSelection();
    void savePresetClicked();
    void loadPresetClicked();
    void paintDeck (juce::Graphics&);

    RiffFattenatorProcessor& proc;
    RiffLookAndFeel lnf;

    juce::Label brand, vendor;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" }, loadBtn { "LOAD" };
    juce::ComboBox presetBox;
    LabeledKnob mixKnob { "MIX", juce::Colour (0xfff0c14d) };

    VuMeter inputMeter;
    VuMeter outputMeter;
    LabeledKnob inputTrim { "TRIM", juce::Colour (0xff9ad0ff) };
    LabeledKnob outputTrim { "TRIM", juce::Colour (0xff9ad0ff) };

    std::unique_ptr<StompPedal> gatePedal, boostPedal, octPedal, dirtPedal, dblPedal, cabPedal;

    juce::Label eqTitle, limTitle, grLabel;
    juce::TextButton eqBypassBtn { "EQ" }, eqFlatBtn { "FLAT" }, limitBtn { "LIMIT" };
    juce::OwnedArray<juce::Slider> eqSliders;
    juce::OwnedArray<juce::Label> eqLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> eqAtts;
    LabeledKnob ceilingKnob { "CEILING", juce::Colour (0xffff8a4d) };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt, inTrimAtt, outTrimAtt, ceilAtt;

    std::shared_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RiffFattenatorEditor)
};
