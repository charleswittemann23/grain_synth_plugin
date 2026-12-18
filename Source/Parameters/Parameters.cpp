#include "Parameters.h"

namespace granular
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto add = [&layout] (const char* id, const char* name, juce::NormalisableRange<float> range,
                                float initial, const char* unit, float displayScale, int decimals)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, initial,
            juce::AudioParameterFloatAttributes().withLabel (unit)
                .withStringFromValueFunction ([=] (float value, int)
                {
                    return juce::String (value * displayScale, decimals) + " " + unit;
                })
                .withValueFromStringFunction ([=] (const juce::String& value)
                {
                    return value.getFloatValue() / displayScale;
                })));
    };
    juce::NormalisableRange<float> size { 5.0f, 500.0f, 0.1f };
    size.setSkewForCentre (80.0f);
    juce::NormalisableRange<float> density { 1.0f, 80.0f, 0.1f };
    density.setSkewForCentre (18.0f);
    const juce::NormalisableRange<float> fraction { 0.0f, 1.0f, 0.0001f };
    add (sizeId, "Size", size, 80.0f, "ms", 1, 1);
    add (densityId, "Density", density, 18.0f, "Hz", 1, 1);
    add (positionId, "Position", fraction, 0.35f, "%", 100, 1);
    add (tuneId, "Tune", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 1, 2);
    add (positionScatterId, "Position Scatter", fraction, 0.0f, "%", 100, 1);
    add (spaceId, "Space", fraction, 0.35f, "%", 100, 1);
    juce::StringArray notes;
    for (int note = 0; note < 128; ++note)
        notes.add (noteLabel (note));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { baseKeyId, 1 }, "Base Key", notes, 60));
    add (startId, "Region Start", fraction, 0.0f, "%", 100, 1);
    add (endId, "Region End", fraction, 1.0f, "%", 100, 1);
    add (timingScatterId, "Timing Scatter", fraction, 0.0f, "%", 100, 1);
    return layout;
}
}
