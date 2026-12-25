#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

class VuMeter : public juce::Component
{
public:
    void setLevels (float rmsL, float rmsR, float peakL, float peakR, bool clip);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;

    juce::String title { "IN" };

private:
    float rmsL = 0, rmsR = 0, peakL = 0, peakR = 0;
    bool clipped = false;
};

class EqPanel : public juce::Component
{
public:
    explicit EqPanel (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void resetFlat();

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::ToggleButton onButton { "EQ" };
    juce::TextButton flatButton { "FLAT" };
    juce::Slider bands[rf::kNumEqBands];
    juce::Label freqLabels[rf::kNumEqBands];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bandAtt[rf::kNumEqBands];
};

class LimiterPanel : public juce::Component
{
public:
    explicit LimiterPanel (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void setGainReduction (float grDb);

private:
    juce::ToggleButton onButton { "LIMIT" };
    juce::Slider ceiling;
    juce::Label ceilingLabel;
    float grDb = 0.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceilAtt;
};

class FootswitchButton : public juce::Component
{
public:
    FootswitchButton() = default;

    void attach (juce::AudioProcessorValueTreeState& state, const juce::String& paramId);
    void setAccent (juce::Colour c) { accent = c; }
    bool getToggleState() const;
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::AudioProcessorValueTreeState* apvts = nullptr;
    juce::String id;
    juce::Colour accent { 0xffe0a24a };
};

class PedalPanel : public juce::Component
{
public:
    struct Spec
    {
        juce::String title;
        juce::Colour chassis;
        juce::Colour accent;
        const char* onId = "";
        std::vector<std::pair<const char*, const char*>> knobs; // id, label
        const char* choiceId = nullptr;
        juce::StringArray choices;
        bool gateLed = false;
    };

    PedalPanel (juce::AudioProcessorValueTreeState& state, Spec spec);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void setLiveLed (bool on, bool gateOpen);

private:
    juce::AudioProcessorValueTreeState& apvts;
    Spec spec;
    FootswitchButton footswitch;
    juce::ComboBox choiceBox;
    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> choiceAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> knobAtts;
    bool enabled = true;
    bool gateOpen = true;
};
