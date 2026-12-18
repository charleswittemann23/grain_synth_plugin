#include "LookAndFeel.h"

namespace granular::ui
{
LookAndFeel::LookAndFeel()
{
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff5b3d2b));
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::ComboBox::backgroundColourId, field);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::arrowColourId, sand);
    setColour (juce::ComboBox::focusedOutlineColourId, sand);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, rust.darker (0.45f));
    setColour (juce::Slider::textBoxTextColourId, sand);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::highlightColourId, rust.darker (0.4f));
    setColour (juce::TooltipWindow::backgroundColourId, field);
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::TooltipWindow::outlineColourId, line);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                       const juce::Colour& base, bool over, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.75f);
    g.setColour (down ? base.darker (0.2f) : over ? base.brighter (0.17f) : base);
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (button.hasKeyboardFocus (true) ? sand : rust.withAlpha (0.7f));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                   float position, float start, float end, juce::Slider& slider)
{
    const auto radius = static_cast<float> (juce::jmin (width, height)) * 0.5f - 6;
    if (radius <= 4)
        return;
    const auto center = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).getCentre();
    const auto angle = start + position * (end - start);
    const auto ring = [=] (float from, float to)
    {
        juce::Path path;
        path.addCentredArc (center.x, center.y, radius, radius, 0.0f, from, to, true);
        return path;
    };
    const juce::PathStrokeType stroke (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (line.brighter (0.1f));
    g.strokePath (ring (start, end), stroke);
    const auto activeStart = slider.getName() == "Tune" ? (start + end) * 0.5f : start;
    if (std::abs (angle - activeStart) > 0.002f)
    {
        g.setColour (amber);
        g.strokePath (ring (juce::jmin (activeStart, angle), juce::jmax (activeStart, angle)), stroke);
    }

    const auto body = juce::Rectangle<float> (2 * (radius - 6), 2 * (radius - 6)).withCentre (center);
    g.setGradientFill ({ juce::Colour (0xff49392f), body.getX(), body.getY(),
                         juce::Colour (0xff2a211c), body.getRight(), body.getBottom(), false });
    g.fillEllipse (body);
    g.setColour (slider.hasKeyboardFocus (true) ? sand : line.brighter (0.22f));
    g.drawEllipse (body, 1.0f);

    const auto point = [=] (float r)
    {
        return center + juce::Point<float> (std::sin (angle) * r, -std::cos (angle) * r);
    };
    g.setColour (sand);
    g.drawLine ({ point (radius - 17), point (radius - 10) }, 2.5f);
}
}
