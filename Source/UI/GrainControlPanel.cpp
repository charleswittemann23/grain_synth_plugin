#include "GrainControlPanel.h"
#include "../Parameters/Parameters.h"

namespace granular::ui
{
GrainControlPanel::GrainControlPanel (juce::AudioProcessorValueTreeState& parameters)
{
    struct Control
    {
        const char* id;
        const char* label;
        const char* tooltip;
    };
    constexpr std::array<Control, controlCount> controls {{
        { sizeId, "Size", "Grain duration at the base note." },
        { densityId, "Density", "Grain launches per second for each held note." },
        { positionId, "Position", "Read location within the selected region." },
        { tuneId, "Tune", "Pitch offset in semitones." },
        { positionScatterId, "Position\nScatter", "Randomizes where grains start within the selected region." },
        { timingScatterId, "Timing\nScatter", "Randomizes the gap between grain launches." },
        { spaceId, "Space", "Spread of grains across the stereo field." }
    }};
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& label = labels[i];
        auto& knob = knobs[i];
        const auto& control = controls[i];
        auto* parameter = parameters.getParameter (control.id);
        const auto name = parameter->getName (24);
        label.setText (control.label, juce::dontSendNotification);
        label.setFont (font (14, true));
        label.setColour (juce::Label::textColourId, ink);
        label.setJustificationType (juce::Justification::centred);
        label.setInterceptsMouseClicks (false, false);
        knob.setName (name);
        knob.setTitle (name);
        knob.setTooltip (juce::String (control.tooltip) + " Double-click to reset.");
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setRotaryParameters (juce::MathConstants<float>::pi * 1.24f,
                                   juce::MathConstants<float>::pi * 2.76f, true);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 24);
        knob.setMouseDragSensitivity (170);
        addAndMakeVisible (label);
        addAndMakeVisible (knob);
        attachments[i] = std::make_unique<Attachment> (parameters, control.id, knob);
        knob.setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
    }
}

void GrainControlPanel::resized()
{
    const auto area = getLocalBounds().reduced (8, 12);
    const auto count = static_cast<int> (knobs.size());
    for (int i = 0; i < count; ++i)
    {
        auto column = area.withLeft (area.getX() + i * area.getWidth() / count)
                          .withRight (area.getX() + (i + 1) * area.getWidth() / count);
        labels[static_cast<size_t> (i)].setBounds (column.removeFromTop (34));
        knobs[static_cast<size_t> (i)].setBounds (column.reduced (3, 0));
    }
}

void GrainControlPanel::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (area, 10);
    g.setColour (line);
    g.drawRoundedRectangle (area, 10, 1);
}
}
