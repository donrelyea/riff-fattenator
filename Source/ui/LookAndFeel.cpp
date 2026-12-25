#include "LookAndFeel.h"

RFLookAndFeel::RFLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg());
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1e22));
    setColour (juce::ComboBox::outlineColourId, steel());
    setColour (juce::ComboBox::textColourId, text());
    setColour (juce::ComboBox::arrowColourId, amber());
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff161a1e));
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a2a12));
    setColour (juce::PopupMenu::highlightedTextColourId, amber());
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a3138));
    setColour (juce::TextButton::textColourOffId, text());
    setColour (juce::Slider::textBoxTextColourId, text());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text());
}

juce::Colour RFLookAndFeel::bg()      { return juce::Colour (0xff101214); }
juce::Colour RFLookAndFeel::deck()    { return juce::Colour (0xff1a1d21); }
juce::Colour RFLookAndFeel::panel()   { return juce::Colour (0xff22272c); }
juce::Colour RFLookAndFeel::steel()   { return juce::Colour (0xff6d7680); }
juce::Colour RFLookAndFeel::text()    { return juce::Colour (0xffe8edf0); }
juce::Colour RFLookAndFeel::muted()   { return juce::Colour (0xff9aa3ab); }
juce::Colour RFLookAndFeel::amber()   { return juce::Colour (0xffe0a24a); }
juce::Colour RFLookAndFeel::cyan()    { return juce::Colour (0xff5ec8d8); }
juce::Colour RFLookAndFeel::danger()  { return juce::Colour (0xffe24b4b); }
juce::Colour RFLookAndFeel::ledOn()   { return juce::Colour (0xff5dff7a); }

void RFLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                      juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (3.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour (0xff0c0e10));
    g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient metal (juce::Colour (0xffd7dde2), c.x - radius * 0.4f, c.y - radius * 0.5f,
                                juce::Colour (0xff4a525a), c.x + radius * 0.5f, c.y + radius * 0.6f, true);
    g.setGradientFill (metal);
    g.fillEllipse (c.x - radius + 2.0f, c.y - radius + 2.0f, (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f);

    g.setColour (juce::Colour (0xff2a3036));
    g.drawEllipse (c.x - radius + 2.0f, c.y - radius + 2.0f, (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f, 1.2f);

    juce::Path pointer;
    const float pr = radius * 0.62f;
    pointer.addRoundedRectangle (-1.3f, -pr, 2.6f, pr * 0.72f, 1.0f);
    g.setColour (slider.findColour (juce::Slider::thumbColourId, true).isTransparent()
                     ? juce::Colour (0xff1a1d20)
                     : slider.findColour (juce::Slider::thumbColourId));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));

    g.setColour (amber().withAlpha (0.85f));
    const float ax = c.x + std::cos (angle - juce::MathConstants<float>::halfPi) * (radius - 3.0f);
    const float ay = c.y + std::sin (angle - juce::MathConstants<float>::halfPi) * (radius - 3.0f);
    g.fillEllipse (ax - 2.2f, ay - 2.2f, 4.4f, 4.4f);
}

void RFLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle, juce::Slider&)
{
    auto track = juce::Rectangle<float> (static_cast<float> (x) + width * 0.5f - 3.0f,
                                         static_cast<float> (y) + 4.0f,
                                         6.0f, static_cast<float> (height) - 8.0f);
    g.setColour (juce::Colour (0xff0d1012));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (steel().withAlpha (0.5f));
    g.drawRoundedRectangle (track, 3.0f, 1.0f);

    const float midY = track.getCentreY();
    g.setColour (muted().withAlpha (0.5f));
    g.drawLine (track.getX() - 3.0f, midY, track.getRight() + 3.0f, midY, 1.0f);

    auto thumb = juce::Rectangle<float> (static_cast<float> (x) + 2.0f, sliderPos - 6.0f,
                                         static_cast<float> (width) - 4.0f, 12.0f);
    juce::ColourGradient cap (juce::Colour (0xffeceff2), thumb.getX(), thumb.getY(),
                              juce::Colour (0xff6a737c), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (cap);
    g.fillRoundedRectangle (thumb, 2.0f);
    g.setColour (amber());
    g.fillRect (thumb.getX() + 3.0f, thumb.getCentreY() - 1.0f, thumb.getWidth() - 6.0f, 2.0f);
}

void RFLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                          bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = down ? juce::Colour (0xff3a2a12) : (highlighted ? juce::Colour (0xff323940) : juce::Colour (0xff2a3138));
    g.setColour (fill);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (steel());
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void RFLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                      bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();
    auto fill = on ? juce::Colour (0xff3a2a12) : juce::Colour (0xff1c2126);
    if (highlighted || down)
        fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? amber() : steel());
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    g.setColour (on ? amber() : muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

void RFLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                  int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
    g.setColour (juce::Colour (0xff1a1e22));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (steel());
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float cx = static_cast<float> (width) - 12.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (box.isEnabled() ? amber() : muted());
    g.fillPath (arrow);
}

juce::Font RFLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.0f));
}

juce::Font RFLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (12.0f, juce::Font::bold));
}

juce::Font RFLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f));
}
