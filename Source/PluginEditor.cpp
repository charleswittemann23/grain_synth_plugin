#include "PluginEditor.h"

using namespace granular::ui;

GranularInstrumentEditor::GranularInstrumentEditor (GranularInstrumentProcessor& p)
    : AudioProcessorEditor (p), processor (p), header (p), waveform (p.parameters), controls (p.parameters)
{
    setLookAndFeel (&style);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (610, 470, 1250, 900);
    for (auto* child : std::array<juce::Component*, 5> { &header, &waveform, &controls, &dust, &motion })
        addAndMakeVisible (*child);
    motion.setClickingTogglesState (true);
    motion.setToggleState (true, juce::dontSendNotification);
    motion.setTooltip ("Toggle the decorative falling dust animation.");
    motion.onClick = [this] { motion.setButtonText (motion.getToggleState() ? "Dust on" : "Dust off"); };
    lastGrainActivity = processor.grainActivityCount();
    setSize (780, 540);
    timerCallback();
    startTimerHz (30);
}

GranularInstrumentEditor::~GranularInstrumentEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void GranularInstrumentEditor::resized()
{
    auto area = getLocalBounds().reduced (24, 0);
    area.removeFromTop (68);
    header.setBounds (area.removeFromTop (61));
    area.removeFromTop (12);
    auto footer = area.removeFromBottom (59);
    motion.setBounds (footer.removeFromRight (120).withSizeKeepingCentre (120, 26).translated (0, -3));
    dust.setBounds (footer.withTrimmedLeft (260).withTrimmedRight (12).withTrimmedTop (3));
    controls.setBounds (area.removeFromBottom (140));
    area.removeFromBottom (14);
    waveform.setBounds (area);
}

void GranularInstrumentEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setGradientFill ({ juce::Colour (0xff38291f), 0.0f, 0.0f,
                         background, static_cast<float> (getWidth()), 150.0f, false });
    g.fillRect (0, 0, getWidth(), 115);
    g.setColour (rust);
    g.fillEllipse (26.0f, 23.0f, 22.0f, 22.0f);
    g.setColour (sand);
    g.drawHorizontalLine (36, 24.0f, 52.0f);
    g.drawHorizontalLine (40, 27.0f, 49.0f);
    g.setColour (ink);
    g.setFont (font (28, true));
    g.drawText ("Granular Synthesis ", 63, 13, getWidth() - 85, 42, juce::Justification::centredLeft);

    const auto footerY = static_cast<float> (getHeight() - 33);
    const auto active = activity.grains > 0 || activity.level > 0.001f;
    g.setColour (active ? amber : line.brighter (0.2f));
    g.fillEllipse (26.0f, footerY - 3, 7.0f, 7.0f);
    g.setColour (muted);
    g.setFont (font (12, true));
    const auto status = active ? juce::String (activity.notes) + " held   ·   " + juce::String (activity.grains) + " grains"
        : activity.notes > 0 ? "MIDI received" : "Waiting for MIDI";
    g.drawText (status, 42, juce::roundToInt (footerY - 12), 210, 24, juce::Justification::centredLeft);
    for (int i = 0; i < 9; ++i)
    {
        g.setColour (activity.level * 15.0f > static_cast<float> (i) ? amber : line);
        g.fillRoundedRectangle (199.0f + i * 8.0f, footerY - 1.0f, 5.0f, 3.0f, 1.3f);
    }
}

void GranularInstrumentEditor::timerCallback()
{
    const auto display = processor.sampleDisplay();
    if (sampleRevision != display.revision)
    {
        sampleRevision = display.revision;
        header.setSample (display);
        waveform.setWaveform (display.waveform);
    }
    const auto previous = activity;
    activity = processor.activity();
    waveform.setDisplay (processor.settings(), activity);
    if (previous.notes != activity.notes || previous.grains != activity.grains
        || std::abs (previous.level - activity.level) > 0.022f
        || (previous.level == 0) != (activity.level == 0))
        repaint (0, getHeight() - 59, 280, 59);

    if (motionPoll++ % 30 == 0)
    {
        motionAllowed = ! systemReducesMotion();
        motion.setEnabled (motionAllowed);
        motion.setButtonText (! motionAllowed ? "Reduced motion" : motion.getToggleState() ? "Dust on" : "Dust off");
        motion.setTooltip (motionAllowed ? "Toggle the decorative falling dust animation."
                                         : "Dust is paused by the macOS Reduce Motion setting.");
    }
    const auto grainActivity = processor.grainActivityCount();
    const auto playing = activity.grains > 0 || grainActivity != lastGrainActivity;
    lastGrainActivity = grainActivity;
    const auto energy = playing ? juce::jlimit (0.56f, 1.0f, activity.level * 3.0f) : 0.0f;
    dust.tick (motionAllowed && motion.getToggleState(), energy);
}
