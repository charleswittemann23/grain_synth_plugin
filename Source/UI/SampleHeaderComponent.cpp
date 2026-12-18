#include "SampleHeaderComponent.h"

namespace granular::ui
{
SampleHeaderComponent::SampleHeaderComponent (GranularInstrumentProcessor& p) : processor (p)
{
    filename.setFont (font (17, true));
    filename.setColour (juce::Label::textColourId, ink);
    details.setFont (font (12));
    details.setColour (juce::Label::textColourId, muted);
    filename.setInterceptsMouseClicks (false, false);
    details.setInterceptsMouseClicks (false, false);
    load.setTooltip ("Load a WAV or AIFF sample, up to 60 seconds.");
    load.onClick = [this] { chooseFile(); };
    baseKey.setTitle ("Base Key");
    baseKey.setTooltip ("The MIDI note that plays the sample at its native pitch when Tune is zero.");
    for (int i = 0; i < 128; ++i)
        baseKey.addItem (noteLabel (i), i + 1);
    addAndMakeVisible (filename);
    addAndMakeVisible (details);
    addAndMakeVisible (load);
    addAndMakeVisible (baseKey);
    baseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.parameters, baseKeyId, baseKey);
    setSample (processor.sampleDisplay());
}

void SampleHeaderComponent::setSample (const SampleStore::Display& view)
{
    load.setButtonText (view.waveform != nullptr ? "Replace sample" : "Load sample");
    const auto meta = view.waveform != nullptr ? view.waveform->metadata : SampleMetadata();
    filename.setText (view.waveform != nullptr ? meta.name : "No sample loaded", juce::dontSendNotification);
    filename.setTooltip (meta.name);
    const auto specification = view.waveform != nullptr
        ? juce::String (meta.frames / meta.rate, 2) + " s   ·   "
            + (meta.channels == 1 ? juce::String ("Mono") : meta.channels == 2 ? juce::String ("Stereo")
                                                                             : juce::String (meta.channels) + " channels")
            + "   ·   " + juce::String (meta.rate / 1000.0, 1) + " kHz"
        : juce::String ("WAV or AIFF   ·   60 s maximum");
    details.setText (view.status.isEmpty() ? specification : view.status, juce::dontSendNotification);
    details.setColour (juce::Label::textColourId, view.error ? juce::Colour (0xffffa78b) : muted);
    details.setTooltip (details.getText());
}

void SampleHeaderComponent::resized()
{
    auto area = getLocalBounds().reduced (14, 7);
    auto key = area.removeFromRight (116);
    key.removeFromTop (16);
    baseKey.setBounds (key.removeFromTop (27));
    area.removeFromRight (14);
    load.setBounds (area.removeFromRight (130).withSizeKeepingCentre (130, 32));
    area.removeFromRight (12);
    filename.setBounds (area.removeFromTop (24));
    details.setBounds (area);
}

void SampleHeaderComponent::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (area, 10);
    g.setColour (line);
    g.drawRoundedRectangle (area, 10, 1);
    g.setColour (muted);
    g.setFont (font (10, true));
    g.drawText ("BASE KEY", getWidth() - 130, 6, 112, 14, juce::Justification::centredLeft);
}

void SampleHeaderComponent::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sample", juce::File(), "*.wav;*.wave;*.aif;*.aiff;*.aifc");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<SampleHeaderComponent> (this)] (const juce::FileChooser& dialog)
        {
            if (safe != nullptr && dialog.getResult() != juce::File())
                safe->processor.loadSample (dialog.getResult());
        });
}
}
