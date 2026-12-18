#pragma once
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

namespace granular::ui
{
class SampleHeaderComponent final : public juce::Component
{
public:
    explicit SampleHeaderComponent (GranularInstrumentProcessor&);
    void setSample (const SampleStore::Display&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void chooseFile();
    GranularInstrumentProcessor& processor;
    juce::TextButton load { "Load sample" };
    juce::ComboBox baseKey;
    juce::Label filename, details;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> baseAttachment;
    std::unique_ptr<juce::FileChooser> chooser;
};
}
