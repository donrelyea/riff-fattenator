#include "Components.h"
#include <cmath>

void FootswitchButton::attach (juce::AudioProcessorValueTreeState& state, const juce::String& paramId)
{
    apvts = &state;
    id = paramId;
}

bool FootswitchButton::getToggleState() const
{
    if (apvts == nullptr)
        return false;
    if (auto* v = apvts->getRawParameterValue (id))
        return v->load() >= 0.5f;
    return false;
}

void FootswitchButton::mouseDown (const juce::MouseEvent&)
{
    if (apvts == nullptr)
        return;
    if (auto* p = apvts->getParameter (id))
    {
        const bool next = ! getToggleState();
        p->beginChangeGesture();
        p->setValueNotifyingHost (next ? 1.0f : 0.0f);
        p->endChangeGesture();
        repaint();
        if (auto* parent = getParentComponent())
            parent->repaint();
    }
}

void FootswitchButton::paint (juce::Graphics& g)
{
    auto sw = getLocalBounds().toFloat().reduced (1.0f);
    juce::ColourGradient metal (juce::Colour (0xffe8edf1), sw.getX(), sw.getY(),
                                juce::Colour (0xff4c545c), sw.getRight(), sw.getBottom(), true);
    g.setGradientFill (metal);
    g.fillEllipse (sw);
    g.setColour (juce::Colour (0xff1a1d20));
    g.drawEllipse (sw.reduced (1.0f), 1.8f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.drawEllipse (sw.reduced (4.0f), 1.0f);
    g.setColour (getToggleState() ? accent : juce::Colour (0xff2b3136));
    g.fillEllipse (sw.reduced (sw.getWidth() * 0.30f));
}

void VuMeter::setLevels (float newRmsL, float newRmsR, float newPeakL, float newPeakR, bool clip)
{
    rmsL = newRmsL; rmsR = newRmsR; peakL = newPeakL; peakR = newPeakR;
    if (clip) clipped = true;
    repaint();
}

void VuMeter::mouseDown (const juce::MouseEvent&)
{
    clipped = false;
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (RFLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (RFLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (RFLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (title, getLocalBounds().removeFromTop (18), juce::Justification::centred);

    auto meterArea = getLocalBounds().reduced (10, 22);
    auto clipLed = meterArea.removeFromBottom (12);
    meterArea.removeFromBottom (4);
    const int gap = 6;
    auto left = meterArea.removeFromLeft ((meterArea.getWidth() - gap) / 2);
    meterArea.removeFromLeft (gap);
    auto right = meterArea;

    auto drawBar = [&] (juce::Rectangle<int> area, float rms, float peak)
    {
        g.setColour (juce::Colour (0xff0d1012));
        g.fillRoundedRectangle (area.toFloat(), 3.0f);
        const float rmsN = juce::jlimit (0.0f, 1.0f, std::pow (std::max (rms, 0.0f), 0.5f));
        const float peakN = juce::jlimit (0.0f, 1.0f, std::pow (std::max (peak, 0.0f), 0.5f));
        auto fill = area.toFloat().reduced (2.0f);
        const float h = fill.getHeight() * rmsN;
        auto bar = fill.removeFromBottom (h);
        juce::ColourGradient grad (RFLookAndFeel::ledOn(), bar.getBottomLeft(),
                                   RFLookAndFeel::amber(), bar.getTopLeft(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar, 2.0f);
        const float py = fill.getBottom() - fill.getHeight() * peakN;
        g.setColour (RFLookAndFeel::cyan());
        g.fillRect (area.getX() + 2.0f, py, static_cast<float> (area.getWidth() - 4), 2.0f);
    };

    drawBar (left, rmsL, peakL);
    drawBar (right, rmsR, peakR);

    g.setColour (clipped ? RFLookAndFeel::danger() : RFLookAndFeel::steel());
    g.fillEllipse (clipLed.toFloat().withSizeKeepingCentre (10.0f, 10.0f));
}

EqPanel::EqPanel (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    onButton.setClickingTogglesState (true);
    addAndMakeVisible (onButton);
    addAndMakeVisible (flatButton);
    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, rf::ParameterIds::eqOn, onButton);
    flatButton.onClick = [this] { resetFlat(); };

    for (int i = 0; i < rf::kNumEqBands; ++i)
    {
        bands[i].setSliderStyle (juce::Slider::LinearVertical);
        bands[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (bands[i]);
        freqLabels[i].setText (rf::kEqBandLabels[static_cast<size_t> (i)], juce::dontSendNotification);
        freqLabels[i].setJustificationType (juce::Justification::centred);
        freqLabels[i].setColour (juce::Label::textColourId, RFLookAndFeel::muted());
        addAndMakeVisible (freqLabels[i]);
        bandAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            state, rf::kEqBandIds[static_cast<size_t> (i)], bands[i]);
    }
}

void EqPanel::resetFlat()
{
    for (int i = 0; i < rf::kNumEqBands; ++i)
        if (auto* p = apvts.getParameter (rf::kEqBandIds[static_cast<size_t> (i)]))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
}

void EqPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (RFLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (RFLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (RFLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("GRAPHIC EQ", getLocalBounds().removeFromTop (18), juce::Justification::centred);
}

void EqPanel::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (16);
    auto top = r.removeFromTop (22);
    onButton.setBounds (top.removeFromLeft (40));
    flatButton.setBounds (top.removeFromRight (48));
    auto labels = r.removeFromBottom (16);
    const int w = r.getWidth() / rf::kNumEqBands;
    for (int i = 0; i < rf::kNumEqBands; ++i)
    {
        bands[i].setBounds (r.removeFromLeft (w).reduced (2, 2));
        freqLabels[i].setBounds (labels.removeFromLeft (w));
    }
}

LimiterPanel::LimiterPanel (juce::AudioProcessorValueTreeState& state)
{
    onButton.setClickingTogglesState (true);
    addAndMakeVisible (onButton);
    ceiling.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ceiling.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 16);
    addAndMakeVisible (ceiling);
    ceilingLabel.setText ("CEILING", juce::dontSendNotification);
    ceilingLabel.setJustificationType (juce::Justification::centred);
    ceilingLabel.setColour (juce::Label::textColourId, RFLookAndFeel::muted());
    addAndMakeVisible (ceilingLabel);
    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, rf::ParameterIds::limiterOn, onButton);
    ceilAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, rf::ParameterIds::limiterCeiling, ceiling);
}

void LimiterPanel::setGainReduction (float value)
{
    grDb = value;
    repaint();
}

void LimiterPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (RFLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (RFLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (RFLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("LIMITER", getLocalBounds().removeFromTop (16), juce::Justification::centred);

    auto gr = getLocalBounds().reduced (8).removeFromBottom (16).toFloat();
    g.setColour (juce::Colour (0xff0d1012));
    g.fillRoundedRectangle (gr, 3.0f);
    const float amt = juce::jlimit (0.0f, 1.0f, -grDb / 12.0f);
    g.setColour (RFLookAndFeel::amber());
    g.fillRoundedRectangle (gr.getX(), gr.getY(), gr.getWidth() * amt, gr.getHeight(), 3.0f);
    g.setColour (RFLookAndFeel::text());
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("GR " + juce::String (grDb, 1) + " dB", gr.toNearestInt(), juce::Justification::centred);
}

void LimiterPanel::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (16);
    r.removeFromBottom (18);
    onButton.setBounds (r.removeFromTop (22).reduced (18, 0));
    ceilingLabel.setBounds (r.removeFromTop (14));
    ceiling.setBounds (r.reduced (8, 0));
}

PedalPanel::PedalPanel (juce::AudioProcessorValueTreeState& state, Spec s)
    : apvts (state), spec (std::move (s))
{
    footswitch.setAccent (spec.accent);
    footswitch.attach (apvts, spec.onId);
    addAndMakeVisible (footswitch);

    if (spec.choiceId != nullptr)
    {
        for (int i = 0; i < spec.choices.size(); ++i)
            choiceBox.addItem (spec.choices[i], i + 1);
        addAndMakeVisible (choiceBox);
        choiceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, spec.choiceId, choiceBox);
    }

    for (const auto& knob : spec.knobs)
    {
        auto slider = std::make_unique<juce::Slider>();
        slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.15f,
                                     juce::MathConstants<float>::pi * 2.85f, true);
        addAndMakeVisible (*slider);
        knobAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, knob.first, *slider));
        knobs.push_back (std::move (slider));

        auto lab = std::make_unique<juce::Label>();
        lab->setText (knob.second, juce::dontSendNotification);
        lab->setJustificationType (juce::Justification::centred);
        lab->setColour (juce::Label::textColourId, juce::Colour (0xfff2efe6));
        lab->setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        addAndMakeVisible (*lab);
        labels.push_back (std::move (lab));
    }
}

void PedalPanel::setLiveLed (bool on, bool open)
{
    enabled = on;
    gateOpen = open;
    repaint();
}

void PedalPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient chassis (spec.chassis.brighter (0.12f), r.getX(), r.getY(),
                                  spec.chassis.darker (0.25f), r.getX(), r.getBottom(), false);
    g.setGradientFill (chassis);
    g.fillRoundedRectangle (r, 10.0f);

    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (r.reduced (1.5f), 9.0f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.4f);

    auto stripe = r.removeFromTop (8.0f);
    g.setColour (spec.accent);
    g.fillRoundedRectangle (stripe.reduced (8.0f, 1.5f), 2.0f);

    g.setColour (juce::Colour (0xfff4efe4));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (spec.title, getLocalBounds().removeFromTop (28).reduced (6, 8), juce::Justification::centred);

    const bool on = footswitch.getToggleState();
    juce::Colour led = on ? spec.accent.brighter (0.35f) : juce::Colour (0xff2a2a2a);
    if (spec.gateLed && on)
        led = gateOpen ? RFLookAndFeel::ledOn() : RFLookAndFeel::danger();
    auto ledR = juce::Rectangle<float> (static_cast<float> (getWidth()) * 0.5f - 6.0f, 30.0f, 12.0f, 12.0f);
    g.setColour (led.withAlpha (on ? 0.35f : 0.0f));
    g.fillEllipse (ledR.expanded (5.0f));
    g.setColour (led);
    g.fillEllipse (ledR);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillEllipse (ledR.reduced (3.2f).translated (-1.2f, -1.2f));
}

void PedalPanel::resized()
{
    auto r = getLocalBounds().reduced (8, 6);
    r.removeFromTop (36);
    if (spec.choiceId != nullptr)
        choiceBox.setBounds (r.removeFromTop (22).reduced (4, 1));

    auto foot = r.removeFromBottom (58);
    footswitch.setBounds (foot.withSizeKeepingCentre (46, 46));

    const int n = static_cast<int> (knobs.size());
    if (n <= 0)
        return;

    const int cols = n <= 3 ? 1 : 2;
    const int rows = (n + cols - 1) / cols;
    const int cellW = r.getWidth() / cols;
    const int cellH = r.getHeight() / std::max (1, rows);

    for (int i = 0; i < n; ++i)
    {
        const int col = i % cols;
        const int row = i / cols;
        auto cell = juce::Rectangle<int> (r.getX() + col * cellW, r.getY() + row * cellH, cellW, cellH);
        labels[static_cast<size_t> (i)]->setBounds (cell.removeFromBottom (14));
        knobs[static_cast<size_t> (i)]->setBounds (cell.reduced (6, 2));
    }
}
