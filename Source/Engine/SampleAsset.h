#pragma once
#include <JuceHeader.h>
#include <array>

namespace granular
{
inline constexpr double maxSampleSeconds = 60.0;
inline constexpr size_t maxSampleBytes = 128u * 1024u * 1024u;
inline constexpr int maxSampleChannels = 8;
inline constexpr int waveformBins = 1024;

struct SampleMetadata
{
    juce::String name;
    double rate = 0;
    int frames = 0, channels = 0;
    bool valid() const noexcept;
    bool operator== (const SampleMetadata&) const = default;
};

struct EncodedSample
{
    SampleMetadata metadata;
    juce::MemoryBlock bytes;
};

struct Waveform
{
    SampleMetadata metadata;
    std::array<std::array<float, 2>, waveformBins> peaks {};
};

struct SampleAsset
{
    std::shared_ptr<const EncodedSample> encoded;
    std::shared_ptr<const Waveform> waveform;
    juce::AudioBuffer<float> audio;
    uint64_t generation = 0;
};

std::unique_ptr<SampleAsset> decodeSample (const juce::File&, juce::String& error);
std::unique_ptr<SampleAsset> decodeSample (std::shared_ptr<const EncodedSample>, juce::String& error);
}
