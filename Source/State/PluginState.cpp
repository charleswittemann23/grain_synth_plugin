#include "PluginState.h"
#include "../Parameters/Parameters.h"
#include <cmath>
#include <cstdlib>
#include <optional>

namespace granular
{
namespace
{
constexpr int version = 2, combinedScatterVersion = 1;
constexpr int headerBytes = 36, maxTreeBytes = 16384, maxNameBytes = 1024;
constexpr char magic[] = "GRAI";

bool validParameters (const juce::ValueTree& tree, bool combinedScatter)
{
    const auto expectedCount = static_cast<int> (parameterIds.size()) - (combinedScatter ? 1 : 0);
    if (! tree.hasType (stateTreeType) || tree.getNumChildren() != expectedCount)
        return false;
    std::array<bool, parameterIds.size()> present {};
    for (const auto child : tree)
    {
        if (! child.hasType ("PARAM") || child.getNumChildren() != 0 || ! child.hasProperty ("value"))
            return false;
        const auto id = child["id"].toString();
        if (combinedScatter && id == timingScatterId)
            return false;
        const auto it = std::find_if (parameterIds.begin(), parameterIds.end(), [&] (const char* p) { return id == p; });
        if (it == parameterIds.end())
            return false;
        const auto index = static_cast<size_t> (it - parameterIds.begin());
        if (present[index])
            return false;
        present[index] = true;
        const auto valueText = child["value"].toString();
        const auto* first = valueText.toRawUTF8();
        char* end = nullptr;
        const auto value = std::strtod (first, &end);
        if (first == end || *end != 0 || ! std::isfinite (value) || std::abs (value) > 1000000.0)
            return false;
    }
    return true;
}
}

void writeState (juce::MemoryBlock& destination, const PluginState& state)
{
    const auto tree = state.parameters.createXml()->toString (juce::XmlElement::TextFormat().singleLine());
    const auto* sample = state.sample.get();
    const auto name = sample != nullptr ? sample->metadata.name : juce::String();
    const auto treeBytes = tree.getNumBytesAsUTF8();
    const auto nameBytes = name.getNumBytesAsUTF8();
    const auto payloadBytes = sample != nullptr ? sample->bytes.getSize() : 0;
    destination.setSize (headerBytes + treeBytes + nameBytes + payloadBytes);
    juce::MemoryOutputStream stream (destination.getData(), destination.getSize());
    stream.write (magic, 4);
    stream.writeInt (version);
    stream.writeInt (static_cast<int> (treeBytes));
    stream.writeInt (static_cast<int> (nameBytes));
    stream.writeInt (static_cast<int> (payloadBytes));
    stream.writeDouble (sample != nullptr ? sample->metadata.rate : 0);
    stream.writeInt (sample != nullptr ? sample->metadata.frames : 0);
    stream.writeInt (sample != nullptr ? sample->metadata.channels : 0);
    stream.write (tree.toRawUTF8(), treeBytes);
    stream.write (name.toRawUTF8(), nameBytes);
    if (sample != nullptr)
        stream.write (sample->bytes.getData(), payloadBytes);
}

std::optional<PluginState> readState (const void* data, int size, juce::String& error)
{
    error = "The saved plug-in state is incomplete or invalid.";
    if (data == nullptr || size < headerBytes)
        return {};
    juce::MemoryInputStream stream (data, static_cast<size_t> (size), false);
    char tag[4] {};
    if (stream.read (tag, sizeof tag) != sizeof tag || std::memcmp (tag, magic, sizeof tag) != 0)
        return {};
    const auto savedVersion = stream.readInt();
    const auto combinedScatter = savedVersion == combinedScatterVersion;
    if (savedVersion != version && ! combinedScatter)
    {
        error = "This project uses an unsupported plug-in state version.";
        return {};
    }
    const auto treeBytes = stream.readInt();
    const auto nameBytes = stream.readInt();
    const auto payloadBytes = stream.readInt();
    SampleMetadata metadata;
    metadata.rate = stream.readDouble();
    metadata.frames = stream.readInt();
    metadata.channels = stream.readInt();
    if (treeBytes <= 0 || treeBytes > maxTreeBytes || nameBytes < 0 || nameBytes > maxNameBytes
        || payloadBytes < 0 || static_cast<size_t> (payloadBytes) > maxSampleBytes
        || headerBytes + static_cast<int64_t> (treeBytes) + nameBytes + payloadBytes != size)
        return {};

    const auto* bytes = static_cast<const char*> (data) + headerBytes;
    const auto treeText = juce::String::fromUTF8 (bytes, treeBytes);
    // Both versions use a flat APVTS tree.
    const std::string_view xmlBytes (bytes, static_cast<size_t> (treeBytes));
    if (xmlBytes.find ("<!") != std::string_view::npos
        || xmlBytes.find ('\0') != std::string_view::npos
        || std::count (xmlBytes.begin(), xmlBytes.end(), '<') > 20)
        return {};
    auto xml = juce::parseXML (treeText);
    if (xml == nullptr)
        return {};
    auto tree = juce::ValueTree::fromXml (*xml);
    if (! validParameters (tree, combinedScatter))
        return {};
    if (combinedScatter)
    {
        const auto previousScatter = tree.getChildWithProperty ("id", positionScatterId);
        juce::ValueTree timingScatter ("PARAM");
        timingScatter.setProperty ("id", timingScatterId, nullptr);
        timingScatter.setProperty ("value", previousScatter["value"], nullptr);
        tree.appendChild (timingScatter, nullptr);
    }

    if (payloadBytes == 0)
    {
        if (nameBytes != 0 || metadata.rate != 0 || metadata.frames != 0 || metadata.channels != 0)
            return {};
        return PluginState { std::move (tree), nullptr };
    }
    if (nameBytes == 0)
        return {};
    metadata.name = juce::String::fromUTF8 (bytes + treeBytes, nameBytes);
    if (! metadata.valid() || metadata.name.getNumBytesAsUTF8() != static_cast<size_t> (nameBytes))
        return {};

    auto sample = std::make_shared<EncodedSample>();
    sample->metadata = std::move (metadata);
    sample->bytes.append (bytes + treeBytes + nameBytes, static_cast<size_t> (payloadBytes));
    return PluginState { std::move (tree), std::move (sample) };
}
}
