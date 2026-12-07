#include "PluginEditor.h"

DubstepMIDIEditor::DubstepMIDIEditor (DubstepMIDIProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      lane0 (p, 0), lane1 (p, 1), lane2 (p, 2)
{
    setLookAndFeel (&wollerLnf);
    setSize (700, 420);

    // Key selector
    for (int i = 0; i < 12; ++i)
        keyBox.addItem (noteNames[i], i + 1);
    keyBox.setSelectedId (proc.getRootNote() + 1, juce::dontSendNotification);
    keyBox.onChange = [this] { proc.setRootNote (keyBox.getSelectedId() - 1); };
    addAndMakeVisible (keyBox);

    // Scale selector
    scaleBox.addItem ("Minor",    1);
    scaleBox.addItem ("Phrygian", 2);
    scaleBox.addItem ("Dorian",   3);
    scaleBox.setSelectedId ((int) proc.getScale() + 1, juce::dontSendNotification);
    scaleBox.onChange = [this] { proc.setScale ((woller::Scale)(scaleBox.getSelectedId() - 1)); };
    addAndMakeVisible (scaleBox);

    // Intensity selector
    intensityBox.addItem ("Low",    1);
    intensityBox.addItem ("Medium", 2);
    intensityBox.addItem ("High",   3);
    intensityBox.setSelectedId ((int) proc.getIntensity() + 1, juce::dontSendNotification);
    intensityBox.onChange = [this] { proc.setIntensity ((woller::Intensity)(intensityBox.getSelectedId() - 1)); };
    addAndMakeVisible (intensityBox);

    // Chop mode selector
    chopBox.addItem ("Off",   1);
    chopBox.addItem ("Bars",  2);
    chopBox.addItem ("Beats", 3);
    chopBox.setSelectedId ((int) proc.getChopMode() + 1, juce::dontSendNotification);
    chopBox.onChange = [this] { proc.setChopMode ((woller::ChopMode)(chopBox.getSelectedId() - 1)); };
    addAndMakeVisible (chopBox);

    // Diversity selector
    diversityBox.addItem ("Low",    1);
    diversityBox.addItem ("Medium", 2);
    diversityBox.addItem ("High",   3);
    diversityBox.setSelectedId ((int) proc.getDiversity() + 1, juce::dontSendNotification);
    diversityBox.onChange = [this] { proc.setDiversity ((woller::Diversity)(diversityBox.getSelectedId() - 1)); };
    addAndMakeVisible (diversityBox);

    // Buttons
    generateBtn.onClick = [this]
    {
        proc.generate();
        repaint();
        lane0.repaint();
        lane1.repaint();
        lane2.repaint();
    };
    addAndMakeVisible (generateBtn);

    regenBtn.onClick = [this]
    {
        proc.generate();
        repaint();
        lane0.repaint();
        lane1.repaint();
        lane2.repaint();
    };
    addAndMakeVisible (regenBtn);

    // Lane displays
    addAndMakeVisible (lane0);
    addAndMakeVisible (lane1);
    addAndMakeVisible (lane2);
}

void DubstepMIDIEditor::paint (juce::Graphics& g)
{
    // Full background
    g.fillAll (woller::Colours::bg);

    auto bounds = getLocalBounds();

    // Header panel
    auto header = bounds.removeFromTop (50).toFloat();
    woller::drawGlossPanel (g, header.reduced (4, 4), 10.0f);

    // "WOLLER" neon text top-left
    woller::drawNeonText (g, "WOLLER", juce::Rectangle<int> (14, 12, 100, 30), 15.0f);

    // Plugin title
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.setColour (woller::Colours::text);
    g.drawText ("DUBSTEP MIDI GENERATOR", juce::Rectangle<int> (110, 12, 300, 30),
                juce::Justification::centredLeft, false);

    // Version number top-right
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (woller::Colours::textDim);
    g.drawText ("v1.3.0", juce::Rectangle<int> (getWidth() - 70, 14, 60, 24),
                juce::Justification::centredRight, false);

    // Control labels — 5 controls fitted across 700px
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (woller::Colours::textDim);
    g.drawText ("KEY",       juce::Rectangle<int> (14,  60, 50,  18), juce::Justification::centredLeft);
    g.drawText ("SCALE",     juce::Rectangle<int> (120, 60, 60,  18), juce::Justification::centredLeft);
    g.drawText ("INTENSITY", juce::Rectangle<int> (248, 60, 90,  18), juce::Justification::centredLeft);
    g.drawText ("DIVERSITY", juce::Rectangle<int> (374, 60, 90,  18), juce::Justification::centredLeft);
    g.drawText ("CHOP",      juce::Rectangle<int> (500, 60, 60,  18), juce::Justification::centredLeft);

    // BPM display
    g.setColour (woller::Colours::neon.withAlpha (0.7f));
    g.setFont (juce::FontOptions (11.0f));
    juce::String bpmText = juce::String (proc.getHostBpm(), 1) + " BPM";
    g.drawText (bpmText, juce::Rectangle<int> (getWidth() - 100, 65, 90, 18),
                juce::Justification::centredRight);
}

void DubstepMIDIEditor::resized()
{
    // Controls row — 5 controls fitted across 700px
    keyBox       .setBounds (14,  80, 90,  28);
    scaleBox     .setBounds (120, 80, 112, 28);
    intensityBox .setBounds (248, 80, 110, 28);
    diversityBox .setBounds (374, 80, 110, 28);
    chopBox      .setBounds (500, 80, 90,  28);

    // Lane displays
    int laneY = 120;
    int laneH = 72;
    int laneW = getWidth() - 28;
    lane0.setBounds (14, laneY,               laneW, laneH);
    lane1.setBounds (14, laneY + laneH + 8,   laneW, laneH);
    lane2.setBounds (14, laneY + 2*(laneH+8), laneW, laneH);

    // Buttons
    int btnY = laneY + 3 * (laneH + 8) + 4;
    int btnW = 140;
    int btnH = 34;
    int gap  = 30;
    int totalW = btnW * 2 + gap;
    int startX = (getWidth() - totalW) / 2;
    generateBtn.setBounds (startX,            btnY, btnW, btnH);
    regenBtn   .setBounds (startX + btnW + gap, btnY, btnW, btnH);
}
