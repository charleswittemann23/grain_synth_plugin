#include "WaveformComponent.h"

namespace granular::ui
{
WaveformComponent::WaveformComponent (juce::AudioProcessorValueTreeState& parameters)
    : startParam (parameters.getParameter (startId)), endParam (parameters.getParameter (endId)),
      positionParam (parameters.getParameter (positionId))
{
    setTitle ("Sample waveform");
    setDescription ("Drag the lower handles to set the region. Drag the upper marker to change Position.");
    activity.cursors.fill (-1.0f);
}

WaveformComponent::~WaveformComponent()
{
    if (dragging != nullptr)
        dragging->endChangeGesture();
}

juce::Rectangle<float> WaveformComponent::plot() const
{
    return getLocalBounds().toFloat().reduced (17, 0).withTrimmedTop (13).withTrimmedBottom (35);
}

float WaveformComponent::xFor (float proportion) const
{
    const auto area = plot();
    return area.getX() + proportion * area.getWidth();
}

void WaveformComponent::setWaveform (std::shared_ptr<const Waveform> next)
{
    if (waveform != next)
    {
        waveform = std::move (next);
        rebuildPath();
        repaint();
    }
}

void WaveformComponent::setDisplay (Settings next, Activity snapshot)
{
    const auto changed = next.start != settings.start || next.end != settings.end
        || next.position != settings.position || snapshot.cursors != activity.cursors;
    settings = next;
    activity = snapshot;
    if (changed)
        repaint();
}

void WaveformComponent::resized()
{
    rebuildPath();
}

void WaveformComponent::rebuildPath()
{
    peaks.clear();
    if (waveform == nullptr || plot().isEmpty())
        return;
    const auto area = plot();
    const auto center = area.getCentreY();
    const auto height = area.getHeight() * 0.39f;
    const auto step = static_cast<int> (waveformBins / juce::jmax (1.0f, area.getWidth())) + 1;
    for (int i = 0; i < waveformBins; i += step)
    {
        const auto x = xFor (static_cast<float> (i) / (waveformBins - 1));
        float low = 0, high = 0;
        for (int bin = i; bin < juce::jmin (i + step, waveformBins); ++bin)
        {
            low = juce::jmin (low, waveform->peaks[static_cast<size_t> (bin)][0]);
            high = juce::jmax (high, waveform->peaks[static_cast<size_t> (bin)][1]);
        }
        peaks.startNewSubPath (x, center - juce::jmin (1.0f, high) * height - 0.45f);
        peaks.lineTo (x, center - juce::jmax (-1.0f, low) * height + 0.45f);
    }
}

void WaveformComponent::paint (juce::Graphics& g)
{
    const auto frame = getLocalBounds().toFloat().reduced (0.5f);
    const auto area = plot();
    g.setColour (field);
    g.fillRoundedRectangle (frame, 10);
    g.setColour (line);
    g.drawRoundedRectangle (frame, 10, 1);
    if (area.isEmpty())
        return;

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (area.getSmallestIntegerContainer());
        g.setGradientFill ({ juce::Colour (0xff34251f), 0.0f, area.getY(),
                             field, 0.0f, area.getBottom(), false });
        g.fillRect (area);
        g.setColour (rust.withAlpha (0.21f));
        const auto sun = juce::Rectangle<float> (76, 76).withCentre (
            { area.getRight() - area.getWidth() * 0.17f, area.getCentreY() - 24 });
        g.fillEllipse (sun);
        for (int i = 0; i <= 8; ++i)
        {
            g.setColour (line.withAlpha (0.60f));
            const auto x = xFor (static_cast<float> (i) / 8);
            g.drawVerticalLine (juce::roundToInt (x), area.getY(), area.getBottom());
        }
        g.setColour (line.brighter (0.1f));
        g.drawHorizontalLine (juce::roundToInt (area.getCentreY()), area.getX(), area.getRight());
        if (waveform != nullptr)
        {
            const auto region = Region::from (settings.start, settings.end);
            const auto a = xFor (region.start), b = xFor (region.end);
            const auto selection = area.withLeft (a).withRight (b);
            g.setColour (rust.withAlpha (0.17f));
            g.fillRect (selection);
            for (const auto cursor : activity.cursors)
                if (cursor >= region.start && cursor <= region.end)
                {
                    const auto x = xFor (cursor);
                    g.setColour (amber.withAlpha (0.12f));
                    g.fillRect (area.withLeft (juce::jmax (a, x - 3.0f)).withRight (juce::jmin (b, x + 6.0f)));
                }
            g.setColour (sand.withAlpha (0.32f));
            g.strokePath (peaks, juce::PathStrokeType (0.8f));
            {
                juce::Graphics::ScopedSaveState selectionClip (g);
                g.reduceClipRegion (selection.getSmallestIntegerContainer());
                g.setColour (sand);
                g.strokePath (peaks, juce::PathStrokeType (1.0f));
            }
        }
        else
        {
            g.setColour (muted);
            g.setFont (font (14));
            g.drawText ("Load a sample to edit its waveform", area.toNearestInt(), juce::Justification::centred);
        }
    }

    g.setFont (font (11));
    g.setColour (muted);
    const auto labels = juce::Rectangle<float> (area.getX(), area.getBottom() + 11, area.getWidth(), 16).toNearestInt();
    if (waveform == nullptr)
    {
        g.drawText ("SAMPLE WAVEFORM", labels, juce::Justification::centredLeft);
        return;
    }
    const auto region = Region::from (settings.start, settings.end);
    const auto marker = xFor (region.start + (region.end - region.start) * settings.position);
    g.setColour (amber);
    g.drawVerticalLine (juce::roundToInt (marker), area.getY() + 4, area.getBottom());
    juce::Path arrow;
    arrow.addTriangle (marker - 5, area.getY() + 1, marker + 5, area.getY() + 1, marker, area.getY() + 8);
    g.fillPath (arrow);
    g.setColour (sand);
    for (const auto edge : { region.start, region.end })
    {
        const auto x = xFor (edge);
        g.drawVerticalLine (juce::roundToInt (x), area.getY() + 9, area.getBottom() + 6);
        g.fillRoundedRectangle (x - 4, area.getBottom() - 4, 8, 12, 2);
    }

    const auto seconds = waveform->metadata.frames / waveform->metadata.rate;
    g.setColour (muted);
    g.drawText ("0.00 s", labels, juce::Justification::centredLeft);
    g.drawText (juce::String (region.start * seconds, 2) + " – " + juce::String (region.end * seconds, 2) + " s selected",
                labels, juce::Justification::centred);
    g.drawText (juce::String (seconds, 2) + " s", labels, juce::Justification::centredRight);
}

juce::RangedAudioParameter* WaveformComponent::target (juce::Point<float> point)
{
    const auto area = plot();
    if (waveform == nullptr || ! area.expanded (9, 9).contains (point))
        return nullptr;
    const auto position = positionParam->convertFrom0to1 (positionParam->getValue());
    const auto start = startParam->getValue();
    const auto end = endParam->getValue();
    const auto region = Region::from (start, end);
    const auto marker = xFor (region.start + (region.end - region.start) * position);
    const auto distStart = std::abs (point.x - xFor (start));
    const auto distEnd = std::abs (point.x - xFor (end));
    if (point.y <= area.getY() + 16 && std::abs (point.x - marker) <= 10)
        return positionParam;
    if (juce::jmin (distStart, distEnd) <= 9)
    {
        if (distStart == distEnd)
            return point.x < xFor (start) ? startParam : endParam;
        return distStart < distEnd ? startParam : endParam;
    }
    return positionParam;
}

void WaveformComponent::mouseMove (const juce::MouseEvent& event)
{
    setMouseCursor (target (event.position) != nullptr ? juce::MouseCursor::LeftRightResizeCursor
                                                       : juce::MouseCursor::NormalCursor);
}

void WaveformComponent::mouseDown (const juce::MouseEvent& event)
{
    if (! event.mods.isLeftButtonDown() || (dragging = target (event.position)) == nullptr)
        return;
    dragging->beginChangeGesture();
    if (dragging == positionParam)
        mouseDrag (event);
}

void WaveformComponent::mouseDrag (const juce::MouseEvent& event)
{
    if (dragging == nullptr || waveform == nullptr || plot().getWidth() <= 0)
        return;
    const auto area = plot();
    auto fraction = juce::jlimit (0.0f, 1.0f, (event.position.x - area.getX()) / area.getWidth());
    const auto start = startParam->getValue();
    const auto end = endParam->getValue();
    const auto minGap = juce::jmin (0.01f, juce::jmax (0.0001f, 1.0f / (waveform->metadata.frames - 1)));
    if (dragging == positionParam)
    {
        const auto region = Region::from (start, end);
        fraction = juce::jlimit (0.0f, 1.0f, (fraction - region.start) / juce::jmax (0.0001f, region.end - region.start));
    }
    else if ((dragging == startParam && start <= end) || (dragging == endParam && end < start))
    {
        const auto other = dragging == startParam ? end : start;
        fraction = juce::jmin (fraction, juce::jmax (0.0f, other - minGap));
    }
    else
    {
        const auto other = dragging == startParam ? end : start;
        fraction = juce::jmax (fraction, juce::jmin (1.0f, other + minGap));
    }
    dragging->setValueNotifyingHost (dragging->convertTo0to1 (fraction));
}

void WaveformComponent::mouseUp (const juce::MouseEvent&)
{
    if (dragging != nullptr)
    {
        dragging->endChangeGesture();
        dragging = nullptr;
    }
}
}
