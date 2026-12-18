#include "GranularSynthesiser.h"
#include <cmath>

namespace granular
{
void GranularSynthesiser::prepare (double sampleRate)
{
    rate = juce::jlimit (1000.0, 768000.0, sampleRate);
    for (size_t i = 0; i < hann.size(); ++i)
        hann[i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi
                                          * static_cast<float> (i) / static_cast<float> (hann.size() - 1));
    reset();
}

void GranularSynthesiser::reset() noexcept
{
    for (auto& voice : voices)
    {
        voice.held = false;
        voice.count = 0;
    }
    age = sampleGeneration = 0;
    grainCount = 0;
    gain = 1;
    previousLeft = previousRight = tailLeft = tailRight = 0;
    deClick = false;
}

float GranularSynthesiser::randomSigned (uint32_t& rng) noexcept
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (static_cast<float> (rng >> 8) / 8388607.5f) - 1.0f;
}

void GranularSynthesiser::clearVoice (Voice& voice) noexcept
{
    deClick |= voice.count > 0;
    grainCount -= voice.count;
    voice.count = 0;
    voice.held = false;
}

void GranularSynthesiser::noteEvent (const juce::MidiMessageMetadata& event) noexcept
{
    if (event.numBytes < 3)
        return;
    const auto type = event.data[0] & 0xf0;
    const auto channel = event.data[0] & 0x0f;
    const auto note = event.data[1] & 0x7f;
    const auto value = event.data[2] & 0x7f;
    if (type == 0xb0 && (note == 120 || note >= 123))
    {
        for (auto& voice : voices)
            if (voice.channel == channel)
            {
                if (note == 120)
                    clearVoice (voice);
                else
                    voice.held = false;
            }
        return;
    }
    if (type != 0x90 && type != 0x80)
        return;

    for (auto& voice : voices)
        if (voice.held && voice.channel == channel && voice.note == note)
            voice.held = false;
    if (type == 0x80 || value == 0)
        return;

    Voice* next = nullptr;
    const auto priority = [] (const Voice& v) { return std::pair { v.held, v.age }; };
    for (auto& voice : voices)
    {
        if (! voice.held && voice.count == 0)
        {
            next = &voice;
            break;
        }
        if (next == nullptr || priority (voice) < priority (*next))
            next = &voice;
    }
    clearVoice (*next);
    next->age = ++age;
    next->note = note;
    next->channel = channel;
    next->velocity = std::sqrt (static_cast<float> (value) / 127.0f);
    next->held = true;
    next->untilLaunch = 0;
    const auto seed = (static_cast<uint32_t> (note + 1) * 0x85ebca6bu)
                      ^ (static_cast<uint32_t> (channel) << 16);
    next->timingRng = juce::jmax (1u, seed ^ 0xb7e15162u);
    next->positionRng = juce::jmax (1u, seed ^ 0x243f6a88u);
    next->panRng = juce::jmax (1u, seed ^ 0x9e3779b9u);
}

void GranularSynthesiser::launch (Voice& voice, const SampleAsset& asset, Settings s) noexcept
{
    const auto interval = rate / juce::jlimit (1.0f, 80.0f, s.density);
    const auto timing = s.timingScatter > 0 ? randomSigned (voice.timingRng) * s.timingScatter * 0.38 : 0.0;
    voice.untilLaunch += interval * (1.0 + timing);
    if (voice.count == maxVoiceGrains || grainCount == maxGrains)
        return;

    const auto region = Region::from (s.start, s.end);
    const auto& meta = asset.encoded->metadata;
    const auto extent = meta.frames - 1;
    const auto first = juce::jlimit (0, extent - 1, static_cast<int> (std::round (region.start * extent)));
    const auto last = juce::jlimit (first + 1, extent, static_cast<int> (std::round (region.end * extent)));
    const auto offset = s.positionScatter > 0 ? randomSigned (voice.positionRng) * s.positionScatter * 0.45f : 0.0f;
    const auto phase = juce::jlimit (0.0, 1.0, static_cast<double> (s.position + offset));
    const auto semitones = juce::jlimit (-60.0, 60.0, static_cast<double> (voice.note - s.baseKey + s.tune));
    const auto ratio = std::exp2 (semitones / 12.0);

    auto& grain = voice.grains[static_cast<size_t> (voice.count++)];
    ++grainCount;
    grain = {};
    grain.last = last;
    grain.cursor = first + phase * (last - first);
    grain.increment = ratio * meta.rate / rate;
    grain.length = juce::jmax (3, static_cast<int> (std::round (
        rate * juce::jlimit (0.002, 0.5, s.size * 0.001 / ratio))));

    const auto pan = s.space * randomSigned (voice.panRng);
    const auto angle = (1.0f + pan) * juce::MathConstants<float>::pi * 0.25f;
    const auto stereoScale = meta.channels == 1 ? 1.0f : juce::MathConstants<float>::sqrt2;
    grain.midToLeft = std::cos (angle) * voice.velocity * stereoScale;
    grain.midToRight = std::sin (angle) * voice.velocity * stereoScale;
    grain.sideGain = voice.velocity * (1.0f + 0.55f * s.space) * (1.0f - 0.16f * std::abs (pan));
}

void GranularSynthesiser::renderRange (juce::AudioBuffer<float>& output, int start, int end,
                                       const SampleAsset* asset, Settings settings, Activity& activity) noexcept
{
    auto* outLeft = output.getWritePointer (0);
    auto* outRight = output.getWritePointer (1);
    const auto channels = asset != nullptr ? asset->audio.getNumChannels() : 0;
    std::array<const float*, maxSampleChannels> source {};
    for (int channel = 0; channel < channels; ++channel)
        source[static_cast<size_t> (channel)] = asset->audio.getReadPointer (channel);
    const auto overlap = settings.density * settings.size * 0.001f;
    const auto targetGain = 0.50f / std::sqrt (juce::jmax (1.0f, overlap));
    const auto gainStep = static_cast<float> (1.0 / (0.018 * rate));
    const auto tailMultiplier = static_cast<float> (std::exp (-1.0 / (0.001 * rate)));
    for (int i = start; i < end; ++i)
    {
        if (asset == nullptr && ! deClick && std::abs (tailLeft) + std::abs (tailRight) < 1.0e-7f)
            break;

        float left = 0, right = 0;
        if (asset != nullptr)
        {
            for (auto& voice : voices)
            {
                if (voice.held && voice.untilLaunch-- <= 0.0)
                    launch (voice, *asset, settings);

                for (int g = 0; g < voice.count;)
                {
                    auto& grain = voice.grains[static_cast<size_t> (g)];
                    const auto windowPhase = grain.elapsed * static_cast<float> (hann.size() - 1) / (grain.length - 1);
                    const auto windowIndex = static_cast<size_t> (windowPhase);
                    const auto window = hann[windowIndex] + (windowPhase - static_cast<float> (windowIndex))
                        * (hann[juce::jmin (windowIndex + 1, hann.size() - 1)] - hann[windowIndex]);

                    const auto index = static_cast<int> (grain.cursor);
                    const auto after = juce::jmin (index + 1, grain.last);
                    const auto mix = static_cast<float> (grain.cursor - index);
                    const auto read = [index, after, mix] (const float* samples)
                    {
                        return samples[index] + mix * (samples[after] - samples[index]);
                    };
                    auto sampleLeft = read (source[0]);
                    auto sampleRight = channels == 1 ? sampleLeft : read (source[1]);
                    for (int c = 2; c < channels; ++c)
                    {
                        const auto extra = read (source[static_cast<size_t> (c)]);
                        ((c & 1) == 0 ? sampleLeft : sampleRight) += extra;
                    }
                    if (channels > 2)
                    {
                        sampleLeft /= static_cast<float> ((channels + 1) / 2);
                        sampleRight /= static_cast<float> (channels / 2);
                    }
                    const auto mid = (sampleLeft + sampleRight) * 0.5f;
                    const auto side = (sampleLeft - sampleRight) * (0.5f * grain.sideGain);
                    left += (mid * grain.midToLeft + side) * window;
                    right += (mid * grain.midToRight - side) * window;

                    grain.cursor = juce::jmin (static_cast<double> (grain.last), grain.cursor + grain.increment);
                    if (++grain.elapsed < grain.length)
                        ++g;
                    else
                    {
                        --grainCount;
                        grain = voice.grains[static_cast<size_t> (--voice.count)];
                    }
                }
            }
            activity.renderedGrains |= grainCount > 0;
        }

        gain += (targetGain - gain) * gainStep;
        left *= gain;
        right *= gain;
        if (deClick)
        {
            tailLeft = previousLeft - left;
            tailRight = previousRight - right;
            deClick = false;
        }
        left += tailLeft;
        right += tailRight;
        tailLeft *= tailMultiplier;
        tailRight *= tailMultiplier;
        previousLeft = left;
        previousRight = right;
        outLeft[i] = left / (1.0f + std::abs (left));
        outRight[i] = right / (1.0f + std::abs (right));
        activity.level = juce::jmax (activity.level, std::abs (outLeft[i]), std::abs (outRight[i]));
    }
}

Activity GranularSynthesiser::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
                                      const SampleAsset* asset, Settings settings) noexcept
{
    Activity activity;
    activity.cursors.fill (-1.0f);
    const auto generation = asset == nullptr ? 0 : asset->generation;
    if (generation != sampleGeneration)
    {
        sampleGeneration = generation;
        for (auto& voice : voices)
        {
            deClick |= voice.count > 0;
            voice.count = 0;
            voice.untilLaunch = 0;
        }
        grainCount = 0;
    }
    int from = 0;
    const auto frames = buffer.getNumSamples();
    for (const auto event : midi)
    {
        const auto to = juce::jlimit (from, frames, event.samplePosition);
        renderRange (buffer, from, to, asset, settings, activity);
        noteEvent (event);
        from = to;
    }
    renderRange (buffer, from, frames, asset, settings, activity);

    activity.grains = grainCount;
    size_t cursorCount = 0;
    for (const auto& voice : voices)
    {
        activity.notes += voice.held ? 1 : 0;
        for (int i = 0; i < voice.count && cursorCount < activity.cursors.size(); ++i)
            activity.cursors[cursorCount++] = static_cast<float> (
                voice.grains[static_cast<size_t> (i)].cursor / (asset->audio.getNumSamples() - 1));
    }
    return activity;
}
}
