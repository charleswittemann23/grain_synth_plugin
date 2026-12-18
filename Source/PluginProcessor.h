#pragma once
#include <JuceHeader.h>
#include "Engine/GranularSynthesiser.h"
#include "Engine/SampleStore.h"

class GranularInstrumentProcessor final : public juce::AudioProcessor
{
public:
    GranularInstrumentProcessor();
    ~GranularInstrumentProcessor() override = default;

    const juce::String getName() const override { return "Granular Instrument"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    granular::Settings settings() const noexcept;
    granular::Activity activity() const noexcept;
    unsigned grainActivityCount() const noexcept { return grainActivity.load (std::memory_order_relaxed); }
    granular::SampleStore::Display sampleDisplay() const { return samples.display(); }
    void loadSample (juce::File file) { samples.load (std::move (file)); }

    juce::AudioProcessorValueTreeState parameters;

private:
    void publishActivity (const granular::Activity&) noexcept;

    granular::SampleStore samples;
    granular::GranularSynthesiser synth;
    std::array<std::atomic<float>*, granular::parameterIds.size()> controls {};
    static_assert (std::atomic<float>::is_always_lock_free && std::atomic<int>::is_always_lock_free
                   && std::atomic<unsigned>::is_always_lock_free);
    std::atomic<int> notes { 0 }, grains { 0 };
    std::atomic<unsigned> grainActivity { 0 };
    std::atomic<float> level { 0 };
    std::array<std::atomic<float>, 8> cursors {};
    std::mutex stateMutex;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GranularInstrumentProcessor)
};
