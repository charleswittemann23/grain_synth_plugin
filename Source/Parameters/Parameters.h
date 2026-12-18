#pragma once
#include <JuceHeader.h>

namespace granular
{
inline constexpr const char* sizeId = "size";
inline constexpr const char* densityId = "density";
inline constexpr const char* positionId = "position";
inline constexpr const char* tuneId = "tune";
inline constexpr const char* positionScatterId = "scatter";
inline constexpr const char* spaceId = "space";
inline constexpr const char* baseKeyId = "baseKey";
inline constexpr const char* startId = "regionStart";
inline constexpr const char* endId = "regionEnd";
inline constexpr const char* timingScatterId = "timingScatter";
inline constexpr std::array parameterIds { sizeId, densityId, positionId, tuneId,
                                           positionScatterId, spaceId, baseKeyId, startId, endId, timingScatterId };

inline juce::String noteLabel (int note)
{
    return juce::MidiMessage::getMidiNoteName (note, true, true, 4) + "  /  " + juce::String (note);
}

struct Settings
{
    float size, density, position, tune, positionScatter, space, baseKey, start, end, timingScatter;
};

struct Region
{
    float start, end;
    static Region from (float a, float b) noexcept
    {
        return { juce::jlimit (0.0f, 1.0f, juce::jmin (a, b)),
                 juce::jlimit (0.0f, 1.0f, juce::jmax (a, b)) };
    }
};

juce::AudioProcessorValueTreeState::ParameterLayout makeParameterLayout();
}
