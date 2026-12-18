#include "SampleAsset.h"
#include <cmath>
#include <cstring>

namespace granular
{
bool SampleMetadata::valid() const noexcept
{
    return std::isfinite (rate) && rate >= 1000 && rate <= 384000 && frames >= 2
        && channels >= 1 && channels <= maxSampleChannels && frames / rate <= maxSampleSeconds
        && static_cast<uint64_t> (frames) * static_cast<unsigned> (channels) * sizeof (float) <= maxSampleBytes
        && name.isNotEmpty() && name.getNumBytesAsUTF8() <= 1024;
}

namespace
{
bool hasCompleteChunks (const char* data, uint64_t end, bool wave)
{
    uint64_t cursor = 12, sampleBytes = 0, expectedBytes = 0;
    bool haveFormat = false, haveAudio = false;
    while (cursor + 8 <= end)
    {
        const auto* chunk = data + cursor;
        const auto length = static_cast<uint64_t> (wave ? juce::ByteOrder::littleEndianInt (chunk + 4)
                                                       : juce::ByteOrder::bigEndianInt (chunk + 4));
        cursor += 8;
        if (length > end - cursor)
            return false;

        if (std::memcmp (chunk, wave ? "fmt " : "COMM", 4) == 0)
        {
            if (haveFormat || length < (wave ? 16u : 18u))
                return false;
            haveFormat = true;
            if (! wave)
            {
                const auto channels = juce::ByteOrder::bigEndianShort (data + cursor);
                const auto frames = juce::ByteOrder::bigEndianInt (data + cursor + 2);
                const auto bits = juce::ByteOrder::bigEndianShort (data + cursor + 6);
                if (bits != 8 && bits != 16 && bits != 24 && bits != 32)
                    return false;
                expectedBytes = static_cast<uint64_t> (frames) * channels * (bits / 8u);
            }
        }
        else if (std::memcmp (chunk, wave ? "data" : "SSND", 4) == 0)
        {
            if (haveAudio)
                return false;
            haveAudio = true;
            if (wave)
                sampleBytes = length;
            else
            {
                if (length < 8)
                    return false;
                const auto offset = juce::ByteOrder::bigEndianInt (data + cursor);
                if (offset > length - 8)
                    return false;
                sampleBytes = length - 8 - offset;
            }
        }
        cursor += length;
        if ((length & 1u) != 0 && cursor < end)
            ++cursor;
    }
    return cursor == end && haveFormat && haveAudio && sampleBytes > 0 && sampleBytes >= expectedBytes;
}

std::unique_ptr<juce::AudioFormatReader> openReader (const juce::MemoryBlock& bytes)
{
    if (bytes.getSize() < 12)
        return {};
    const auto* data = static_cast<const char*> (bytes.getData());
    const auto little = std::memcmp (data, "RIFF", 4) == 0 && std::memcmp (data + 8, "WAVE", 4) == 0;
    const auto big = std::memcmp (data, "FORM", 4) == 0
        && (std::memcmp (data + 8, "AIFF", 4) == 0 || std::memcmp (data + 8, "AIFC", 4) == 0);
    if (! little && ! big)
        return {};
    const auto chunkSize = [little] (const char* p)
    {
        return little ? juce::ByteOrder::littleEndianInt (p) : juce::ByteOrder::bigEndianInt (p);
    };
    const auto end = static_cast<uint64_t> (chunkSize (data + 4)) + 8;
    if (end < 12 || end > bytes.getSize() || ! hasCompleteChunks (data, end, little))
        return {};

    if (little)
    {
        juce::WavAudioFormat format;
        return std::unique_ptr<juce::AudioFormatReader> (
            format.createReaderFor (new juce::MemoryInputStream (data, static_cast<size_t> (end), false), true));
    }
    juce::AiffAudioFormat format;
    return std::unique_ptr<juce::AudioFormatReader> (
        format.createReaderFor (new juce::MemoryInputStream (data, static_cast<size_t> (end), false), true));
}

std::unique_ptr<SampleAsset> decode (std::shared_ptr<const EncodedSample> source,
                                     std::unique_ptr<juce::AudioFormatReader> reader, juce::String& error)
{
    const auto& meta = source->metadata;
    if (reader == nullptr || reader->lengthInSamples != meta.frames
        || reader->numChannels != static_cast<unsigned> (meta.channels) || reader->sampleRate != meta.rate)
    {
        error = "The WAV or AIFF data does not match its sample metadata.";
        return {};
    }

    auto asset = std::make_unique<SampleAsset>();
    asset->encoded = std::move (source);
    asset->audio.setSize (meta.channels, meta.frames);
    if (! reader->read (&asset->audio, 0, meta.frames, 0, true, true))
    {
        error = "The audio data could not be decoded.";
        return {};
    }
    for (int channel = 0; channel < meta.channels; ++channel)
    {
        auto* samples = asset->audio.getWritePointer (channel);
        for (int frame = 0; frame < meta.frames; ++frame)
        {
            const auto value = samples[frame];
            samples[frame] = std::isfinite (value) ? juce::jlimit (-8.0f, 8.0f, value) : 0.0f;
        }
    }

    auto wave = std::make_shared<Waveform>();
    wave->metadata = meta;
    for (int bin = 0; bin < waveformBins; ++bin)
    {
        const auto first = bin * static_cast<int64_t> (meta.frames) / waveformBins;
        const auto end = juce::jmax (first + 1, (bin + 1) * static_cast<int64_t> (meta.frames) / waveformBins);
        auto& peak = wave->peaks[static_cast<size_t> (bin)];
        peak = { 0, 0 };
        for (int channel = 0; channel < meta.channels; ++channel)
        {
            const auto* samples = asset->audio.getReadPointer (channel);
            for (auto frame = first; frame < end; ++frame)
            {
                peak[0] = juce::jmin (peak[0], samples[frame]);
                peak[1] = juce::jmax (peak[1], samples[frame]);
            }
        }
    }
    asset->waveform = std::move (wave);
    return asset;
}
}

std::unique_ptr<SampleAsset> decodeSample (const juce::File& file, juce::String& error)
{
    auto stream = file.createInputStream();
    if (stream == nullptr || stream->getTotalLength() <= 0)
    {
        error = "The file could not be opened or is empty.";
        return {};
    }
    const auto length = stream->getTotalLength();
    if (length > static_cast<int64_t> (maxSampleBytes))
    {
        error = "The file exceeds the 128 MiB sample limit.";
        return {};
    }
    auto source = std::make_shared<EncodedSample>();
    source->bytes.setSize (static_cast<size_t> (length));
    if (stream->read (source->bytes.getData(), static_cast<int> (length)) != length)
    {
        error = "The file could not be read completely.";
        return {};
    }
    auto reader = openReader (source->bytes);
    if (reader == nullptr || reader->lengthInSamples < 2)
    {
        error = "Choose a valid, non-empty WAV or AIFF file.";
        return {};
    }
    if (reader->sampleRate > 0 && reader->lengthInSamples / reader->sampleRate > maxSampleSeconds)
    {
        error = "The sample exceeds the 60-second limit.";
        return {};
    }
    if (reader->lengthInSamples > std::numeric_limits<int>::max() || reader->numChannels > maxSampleChannels)
    {
        error = "Samples must have at most eight channels and fit in memory.";
        return {};
    }
    source->metadata = { file.getFileName(), reader->sampleRate,
                         static_cast<int> (reader->lengthInSamples), static_cast<int> (reader->numChannels) };
    if (! source->metadata.valid())
    {
        error = "Unsupported sample rate or decoded audio exceeds 128 MiB.";
        return {};
    }
    return decode (source, std::move (reader), error);
}

std::unique_ptr<SampleAsset> decodeSample (std::shared_ptr<const EncodedSample> source, juce::String& error)
{
    jassert (source != nullptr);
    auto reader = openReader (source->bytes);
    return decode (std::move (source), std::move (reader), error);
}
}
