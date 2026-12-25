#include "Widgets.h"

VuMeter::VuMeter (juce::String titleText, std::function<float (int)> peakSource)
    : title (std::move (titleText)), source (std::move (peakSource))
{
    startTimerHz (30);
}

void VuMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff101214));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colour (0xff3a4048));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (title, getLocalBounds().removeFromTop (18), juce::Justification::centred);

    auto meters = getLocalBounds().reduced (8, 22);
    const int gap = 6;
    const int w = (meters.getWidth() - gap) / 2;

    for (int ch = 0; ch < 2; ++ch)
    {
        auto col = meters.removeFromLeft (w);
        if (ch == 0) meters.removeFromLeft (gap);

        g.setColour (juce::Colour (0xff0a0b0c));
        g.fillRoundedRectangle (col.toFloat(), 3.0f);

        const float peak = juce::jlimit (0.0f, 1.2f, source ? source (ch) : 0.0f);
        const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto fill = col.toFloat().reduced (2.0f);
        fill = fill.removeFromBottom (fill.getHeight() * norm);

        juce::ColourGradient grad (juce::Colour (0xff3dff7a), fill.getBottomLeft(),
                                   juce::Colour (0xffff4d4d), juce::Point<float> (fill.getX(), (float) col.getY()), false);
        grad.addColour (0.72, juce::Colour (0xffffd24d));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (fill, 2.0f);
    }
}

void StatusLed::setOn (bool shouldBeOn, juce::Colour colour)
{
    if (on != shouldBeOn || ledColour != colour)
    {
        on = shouldBeOn;
        ledColour = colour;
        repaint();
    }
}

void StatusLed::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0c0d0e));
    g.fillEllipse (r);
    auto glow = on ? ledColour : ledColour.withMultipliedBrightness (0.18f);
    if (on)
    {
        g.setColour (glow.withAlpha (0.35f));
        g.fillEllipse (r.expanded (3.0f));
    }
    g.setColour (glow);
    g.fillEllipse (r.reduced (1.5f));
    g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.12f));
    g.fillEllipse (r.reduced (r.getWidth() * 0.32f).translated (-1.0f, -1.0f));
}

Footswitch::Footswitch()
    : juce::Button ("footswitch")
{
    setClickingTogglesState (true);
}

void Footswitch::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (d, d);

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (r.translated (0.0f, 1.5f));

    juce::ColourGradient metal (juce::Colour (0xffeceff3), r.getCentreX() - d * 0.25f, r.getY(),
                                juce::Colour (0xff6a7078), r.getCentreX() + d * 0.3f, r.getBottom(), true);
    g.setGradientFill (metal);
    g.fillEllipse (r);

    g.setColour (juce::Colour (0xff2a2e33));
    g.drawEllipse (r, 1.4f);

    auto inner = r.reduced (d * 0.22f);
    g.setColour (down || getToggleState() ? juce::Colour (0xffcfd5dc) : juce::Colour (0xff9aa1aa));
    if (highlighted)
        inner = inner.expanded (0.4f);
    g.fillEllipse (inner);
    g.setColour (juce::Colour (0xff3a4048));
    g.drawEllipse (inner, 1.0f);
}

LabeledKnob::LabeledKnob (const juce::String& labelText, juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    addAndMakeVisible (slider);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.88f));
    label.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    addAndMakeVisible (label);
}

void LabeledKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromBottom (14));
    slider.setBounds (r);
}
