#pragma once

#include <JuceHeader.h>

class VuMeter : public juce::Component, private juce::Timer
{
public:
    VuMeter (juce::String titleText, std::function<float (int)> peakSource);
    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    void timerCallback() override { repaint(); }
    juce::String title;
    std::function<float (int)> source;
};

class StatusLed : public juce::Component
{
public:
    void setOn (bool shouldBeOn, juce::Colour colour);
    void paint (juce::Graphics&) override;

private:
    bool on = false;
    juce::Colour ledColour { juce::Colours::lime };
};

class Footswitch : public juce::Button
{
public:
    Footswitch();
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class LabeledKnob : public juce::Component
{
public:
    LabeledKnob (const juce::String& labelText, juce::Colour accent);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
};
