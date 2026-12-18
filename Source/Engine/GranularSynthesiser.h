#pragma once
#include "SampleAsset.h"
#include "../Parameters/Parameters.h"

namespace granular
{
struct Activity
{
    int notes = 0, grains = 0;
    float level = 0.0f;
    bool renderedGrains = false;
    std::array<float, 8> cursors {};
};

class GranularSynthesiser
{
public:
    static constexpr int maxVoices = 16, maxVoiceGrains = 32, maxGrains = 192;
    void prepare (double sampleRate);
    void reset() noexcept;
    Activity render (juce::AudioBuffer<float>&, const juce::MidiBuffer&, const SampleAsset*, Settings) noexcept;

private:
    struct Grain
    {
        double cursor = 0, increment = 0;
        int last = 0, elapsed = 0, length = 0;
        float midToLeft = 1, midToRight = 1, sideGain = 0;
    };

    struct Voice
    {
        std::array<Grain, maxVoiceGrains> grains;
        uint64_t age = 0;
        uint32_t timingRng = 1, positionRng = 1, panRng = 1;
        int channel = 0, note = 0, count = 0;
        float velocity = 0;
        double untilLaunch = 0;
        bool held = false;
    };

    void noteEvent (const juce::MidiMessageMetadata&) noexcept;
    void launch (Voice&, const SampleAsset&, Settings) noexcept;
    void renderRange (juce::AudioBuffer<float>&, int, int, const SampleAsset*, Settings, Activity&) noexcept;
    void clearVoice (Voice&) noexcept;
    static float randomSigned (uint32_t& rng) noexcept;

    std::array<Voice, maxVoices> voices;
    std::array<float, 2049> hann {};
    double rate = 44100;
    uint64_t age = 0, sampleGeneration = 0;
    int grainCount = 0;
    float gain = 1, previousLeft = 0, previousRight = 0;
    float tailLeft = 0, tailRight = 0;
    bool deClick = false;
};
}
