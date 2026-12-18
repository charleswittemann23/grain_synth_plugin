#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "State/PluginState.h"

GranularInstrumentProcessor::GranularInstrumentProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Stereo Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, granular::stateTreeType, granular::makeParameterLayout())
{
    for (size_t i = 0; i < controls.size(); ++i)
        controls[i] = parameters.getRawParameterValue (granular::parameterIds[i]);
    for (auto& cursor : cursors)
        cursor.store (-1.0f);
}

void GranularInstrumentProcessor::prepareToPlay (double rate, int)
{
    synth.prepare (rate);
}

void GranularInstrumentProcessor::releaseResources()
{
    synth.reset();
    granular::Activity idle;
    idle.cursors.fill (-1.0f);
    publishActivity (idle);
}

bool GranularInstrumentProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    return layout.getMainInputChannelSet().isDisabled() && layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

granular::Settings GranularInstrumentProcessor::settings() const noexcept
{
    const auto read = [this] (size_t i) { return controls[i]->load (std::memory_order_relaxed); };
    return { read (0), read (1), read (2), read (3), read (4), read (5), read (6), read (7), read (8), read (9) };
}

void GranularInstrumentProcessor::publishActivity (const granular::Activity& activity) noexcept
{
    notes.store (activity.notes, std::memory_order_relaxed);
    grains.store (activity.grains, std::memory_order_relaxed);
    level.store (activity.level, std::memory_order_relaxed);
    if (activity.renderedGrains)
        grainActivity.store (grainActivity.load (std::memory_order_relaxed) + 1u, std::memory_order_relaxed);
    for (size_t i = 0; i < cursors.size(); ++i)
        cursors[i].store (activity.cursors[i], std::memory_order_relaxed);
}

granular::Activity GranularInstrumentProcessor::activity() const noexcept
{
    granular::Activity result;
    result.notes = notes.load (std::memory_order_relaxed);
    result.grains = grains.load (std::memory_order_relaxed);
    result.level = level.load (std::memory_order_relaxed);
    for (size_t i = 0; i < cursors.size(); ++i)
        result.cursors[i] = cursors[i].load (std::memory_order_relaxed);
    return result;
}

void GranularInstrumentProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();
    if (audio.getNumChannels() >= 2)
    {
        const auto* sample = samples.acquireForAudio();
        const auto activitySnapshot = synth.render (audio, midi, sample, settings());
        samples.releaseFromAudio();
        publishActivity (activitySnapshot);
    }
    midi.clear();
}

void GranularInstrumentProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    const std::lock_guard lock (stateMutex);
    granular::writeState (destination, { parameters.copyState(), samples.stateSample() });
}

void GranularInstrumentProcessor::setStateInformation (const void* data, int size)
{
    const std::lock_guard lock (stateMutex);
    try
    {
        juce::String error;
        if (auto restored = granular::readState (data, size, error))
        {
            parameters.replaceState (restored->parameters);
            samples.restore (std::move (restored->sample));
        }
        else
        {
            samples.reportInvalidState (std::move (error));
        }
    }
    catch (const std::bad_alloc&)
    {
        samples.reportInvalidState ("There is insufficient memory to restore the saved sample.");
    }
}

juce::AudioProcessorEditor* GranularInstrumentProcessor::createEditor()
{
    return new GranularInstrumentEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GranularInstrumentProcessor();
}
