#pragma once
#include <JuceHeader.h>

namespace granular::ui
{
inline const juce::Colour background { 0xff201a17 }, panel { 0xff29211d }, field { 0xff211a17 };
inline const juce::Colour line { 0xff49392e }, muted { 0xffc2a489 }, ink { 0xfff5dfbf };
inline const juce::Colour sand { 0xffe8b77d }, amber { 0xffe89457 }, rust { 0xffb96b48 };

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (14, true); }
};
}
