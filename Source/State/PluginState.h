#pragma once
#include "../Engine/SampleAsset.h"
#include <optional>

namespace granular
{
inline const juce::Identifier stateTreeType { "GRANULAR_PARAMETERS" };

struct PluginState
{
    juce::ValueTree parameters;
    std::shared_ptr<const EncodedSample> sample;
};

void writeState (juce::MemoryBlock&, const PluginState&);
std::optional<PluginState> readState (const void*, int, juce::String& error);
}
