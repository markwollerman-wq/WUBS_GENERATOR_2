#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "WollerLookAndFeel.h"
#include "DubstepRelayEngine.h"

// ── Drag source for a single lane ──────────────────────────────
class LaneDragSource : public juce::Component,
                       public juce::DragAndDropContainer
{
public:
    LaneDragSource (DubstepMIDIProcessor& p, int laneIndex)
        : proc (p), lane (laneIndex) {}

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        woller::drawGlossPanel (g, r, 6.0f);

        // Lane label
        g.setColour (woller::Colours::textDim);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        juce::String label;
        switch (lane)
        {
            case 0: label = "GROTCHA"; break;
            case 1: label = "GROWL";   break;
            case 2: label = "WUBS";    break;
        }
        g.drawText (label, 8, 2, 100, 18, juce::Justification::centredLeft);

        // Draw mini piano-roll if data exists
        if (proc.hasResult())
        {
            auto& laneData = proc.getResult().lanes[lane];
            if (! laneData.notes.empty())
                drawMiniRoll (g, r.reduced (6, 20).withTrimmedTop (4));
        }
        else
        {
            g.setColour (woller::Colours::textDim.withAlpha (0.3f));
            g.setFont (juce::FontOptions (11.0f));
            g.drawText ("(no data)", r, juce::Justification::centred);
        }

        // Drag handle icon
        auto handleR = r.removeFromRight (28).reduced (4, 10);
        g.setColour (woller::Colours::neon.withAlpha (0.6f));
        for (int i = 0; i < 3; ++i)
        {
            float y = handleR.getY() + (float) i * (handleR.getHeight() / 3.0f) + 4.0f;
            g.fillRoundedRectangle (handleR.getX() + 2, y, handleR.getWidth() - 4, 2.0f, 1.0f);
        }
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (! proc.hasResult()) return;

        auto& laneData = proc.getResult().lanes[lane];
        if (laneData.notes.empty()) return;

        // Build a temporary MIDI file
        auto seq = woller::buildMidiSequence (laneData, proc.getHostBpm());

        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (480);
        mf.addTrack (seq);

        juce::MemoryOutputStream mos;
        mf.writeTo (mos);

        // Write to temp file for drag
        auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory);
        auto tempFile = tempDir.getChildFile (laneData.name + ".mid");
        tempFile.replaceWithData (mos.getData(), mos.getDataSize());

        juce::StringArray files;
        files.add (tempFile.getFullPathName());
        performExternalDragDropOfFiles (files, false, this);
    }

    void resized() override {}

private:
    DubstepMIDIProcessor& proc;
    int lane;

    void drawMiniRoll (juce::Graphics& g, juce::Rectangle<float> area)
    {
        auto& laneData = proc.getResult().lanes[lane];
        if (laneData.notes.empty()) return;

        const float totalBeats = 128.0f; // 32 bars
        int minNote = 127, maxNote = 0;
        for (auto& n : laneData.notes)
        {
            minNote = std::min (minNote, n.note);
            maxNote = std::max (maxNote, n.note);
        }
        if (minNote == maxNote) { maxNote = minNote + 12; }
        int noteRange = maxNote - minNote + 1;

        for (auto& n : laneData.notes)
        {
            float x = area.getX() + (n.startBeat / totalBeats) * area.getWidth();
            float w = (n.duration / totalBeats) * area.getWidth();
            float yNorm = 1.0f - (float)(n.note - minNote) / (float) noteRange;
            float y = area.getY() + yNorm * (area.getHeight() - 4.0f);
            float h = std::max (2.0f, area.getHeight() / (float) noteRange);

            g.setColour (woller::Colours::neon.withAlpha (0.85f));
            g.fillRoundedRectangle (x, y, std::max (1.0f, w - 0.5f), h, 1.0f);
        }
    }
};

// ── Main editor ─────────────────────────────────────────────────
class DubstepMIDIEditor : public juce::AudioProcessorEditor
{
public:
    DubstepMIDIEditor (DubstepMIDIProcessor&);
    ~DubstepMIDIEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    DubstepMIDIProcessor& proc;
    woller::WollerLookAndFeel wollerLnf;

    juce::ComboBox keyBox, scaleBox, intensityBox, chopBox;
    juce::TextButton generateBtn { "GENERATE" };
    juce::TextButton regenBtn    { "REGENERATE" };

    LaneDragSource lane0, lane1, lane2;

    static constexpr const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F",
                                                  "F#", "G", "G#", "A", "A#", "B" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubstepMIDIEditor)
};
