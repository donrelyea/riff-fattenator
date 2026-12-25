#include "RiffLookAndFeel.h"

RiffLookAndFeel::RiffLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.9f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff121417));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff5a6068));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1f24));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a4048));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2c3138));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
}

void RiffLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - radius + 1.2f, centre.y - radius + 1.8f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient body (juce::Colour (0xffd8dde3), centre.x - radius * 0.4f, centre.y - radius * 0.5f,
                               juce::Colour (0xff6d737c), centre.x + radius * 0.5f, centre.y + radius * 0.6f, true);
    g.setGradientFill (body);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff2a2e33));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.4f);

    const float inner = radius * 0.72f;
    juce::ColourGradient cap (juce::Colour (0xff3a3f46), centre.x, centre.y - inner,
                              juce::Colour (0xff17191c), centre.x, centre.y + inner, false);
    g.setGradientFill (cap);
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 1.5f, radius - 1.5f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (accent);
    g.strokePath (arc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.3f, -inner + 3.0f, 2.6f, inner * 0.55f, 1.0f);
    g.setColour (accent.brighter (0.25f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void RiffLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float, float,
                                        const juce::Slider::SliderStyle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float trackW = 6.0f;
    auto track = juce::Rectangle<float> (bounds.getCentreX() - trackW * 0.5f, bounds.getY() + 4.0f,
                                         trackW, bounds.getHeight() - 8.0f);
    g.setColour (juce::Colour (0xff101214));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (juce::Colour (0xff3a4048));
    g.drawRoundedRectangle (track, 3.0f, 1.0f);

    const float zeroY = juce::jmap (0.0f, (float) slider.getMinimum(), (float) slider.getMaximum(),
                                    track.getBottom(), track.getY());
    const float fillTop = juce::jmin (sliderPos, zeroY);
    const float fillBot = juce::jmax (sliderPos, zeroY);
    g.setColour (slider.findColour (juce::Slider::thumbColourId));
    g.fillRoundedRectangle (track.getX(), fillTop, track.getWidth(), juce::jmax (2.0f, fillBot - fillTop), 3.0f);

    g.setColour (juce::Colour (0xffe8edf2));
    g.fillRoundedRectangle (bounds.getCentreX() - 9.0f, sliderPos - 4.0f, 18.0f, 8.0f, 2.0f);
    g.setColour (juce::Colour (0xff2a2e33));
    g.drawRoundedRectangle (bounds.getCentreX() - 9.0f, sliderPos - 4.0f, 18.0f, 8.0f, 2.0f, 1.0f);
}

void RiffLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    auto c = button.findColour (juce::TextButton::buttonColourId);
    if (down) c = c.darker (0.2f);
    else if (highlighted) c = c.brighter (0.12f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void RiffLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    juce::Path p;
    const float cx = (float) width - 12.0f;
    const float cy = (float) height * 0.5f;
    p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.fillPath (p);
}

juce::Font RiffLookAndFeel::getComboBoxFont (juce::ComboBox&) { return juce::Font (juce::FontOptions (12.0f)); }
juce::Font RiffLookAndFeel::getLabelFont (juce::Label&) { return juce::Font (juce::FontOptions (11.0f)); }
juce::Font RiffLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return juce::Font (juce::FontOptions (12.0f, juce::Font::bold)); }
