#pragma once
#include "LookAndFeel.h"

namespace granular::ui
{
class GrainControlPanel final : public juce::Component
{
public:
    explicit GrainControlPanel (juce::AudioProcessorValueTreeState&);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    static constexpr size_t controlCount = 7;
    std::array<juce::Label, controlCount> labels;
    std::array<juce::Slider, controlCount> knobs;
    std::array<std::unique_ptr<Attachment>, controlCount> attachments;
};
}
