#pragma once
#include "LookAndFeel.h"
#include "../Engine/GranularSynthesiser.h"

namespace granular::ui
{
class WaveformComponent final : public juce::Component
{
public:
    explicit WaveformComponent (juce::AudioProcessorValueTreeState&);
    ~WaveformComponent() override;
    void setWaveform (std::shared_ptr<const Waveform>);
    void setDisplay (Settings, Activity);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> plot() const;
    float xFor (float proportion) const;
    juce::RangedAudioParameter* target (juce::Point<float>);
    void rebuildPath();

    juce::RangedAudioParameter *startParam, *endParam, *positionParam, *dragging = nullptr;
    std::shared_ptr<const Waveform> waveform;
    juce::Path peaks;
    Settings settings {};
    Activity activity;
};
}
