#pragma once
#include "PluginProcessor.h"
#include "UI/DustAnimationComponent.h"
#include "UI/GrainControlPanel.h"
#include "UI/SampleHeaderComponent.h"
#include "UI/WaveformComponent.h"

class GranularInstrumentEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GranularInstrumentEditor (GranularInstrumentProcessor&);
    ~GranularInstrumentEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    GranularInstrumentProcessor& processor;
    granular::ui::LookAndFeel style;
    granular::ui::SampleHeaderComponent header;
    granular::ui::WaveformComponent waveform;
    granular::ui::GrainControlPanel controls;
    granular::ui::DustAnimationComponent dust;
    juce::TooltipWindow tooltips { this, 650 };
    juce::TextButton motion { "Dust on" };
    uint64_t sampleRevision = std::numeric_limits<uint64_t>::max();
    unsigned lastGrainActivity = 0;
    granular::Activity activity;
    int motionPoll = 0;
    bool motionAllowed = true;
};
