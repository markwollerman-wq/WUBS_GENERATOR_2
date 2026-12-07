// WOLLER family skin: shiny black panels, neon red accents.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace woller
{
namespace Colours
{
    const juce::Colour bg       { 0xff07070a };
    const juce::Colour panel    { 0xff121216 };
    const juce::Colour panelHi  { 0xff1d1d23 };
    const juce::Colour edge     { 0xff2a2a32 };
    const juce::Colour neon     { 0xffff1a3c };
    const juce::Colour neonDim  { 0xff8a0f22 };
    const juce::Colour text     { 0xffe9e9ee };
    const juce::Colour textDim  { 0xff8c8c98 };
    const juce::Colour green    { 0xff22e07a };
    const juce::Colour yellow   { 0xffffc21a };
    const juce::Colour red      { 0xffff2a3c };
}

inline void drawGlossPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 8.0f)
{
    juce::ColourGradient grad (Colours::panelHi, r.getX(), r.getY(),
                               Colours::panel, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);

    auto gloss = r.reduced (1.0f).withHeight (std::min (r.getHeight() * 0.45f, 26.0f));
    g.setGradientFill (juce::ColourGradient (
        juce::Colours::white.withAlpha (0.06f), gloss.getX(), gloss.getY(),
        juce::Colours::transparentWhite, gloss.getX(), gloss.getBottom(), false));
    g.fillRoundedRectangle (gloss, corner);

    g.setColour (Colours::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

inline void drawNeonText (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r,
                          float size, juce::Justification j = juce::Justification::centredLeft,
                          juce::Colour c = Colours::neon)
{
    g.setFont (juce::FontOptions (size, juce::Font::bold));
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (c.withAlpha (0.10f));
        g.drawText (t, r.expanded (i, 0), j, false);
        g.drawText (t, r.expanded (0, i), j, false);
    }
    g.setColour (c);
    g.drawText (t, r, j, false);
}

class WollerLookAndFeel : public juce::LookAndFeel_V4
{
public:
    WollerLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId,  Colours::panel);
        setColour (juce::ComboBox::textColourId,        Colours::text);
        setColour (juce::ComboBox::outlineColourId,     Colours::edge);
        setColour (juce::ComboBox::arrowColourId,       Colours::neon);
        setColour (juce::PopupMenu::backgroundColourId, Colours::panel);
        setColour (juce::PopupMenu::textColourId,       Colours::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::neonDim);
        setColour (juce::PopupMenu::highlightedTextColourId,       Colours::text);
        setColour (juce::TextButton::buttonColourId,    Colours::panel);
        setColour (juce::TextButton::textColourOnId,    Colours::neon);
        setColour (juce::TextButton::textColourOffId,   Colours::neon);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& btn, const juce::Colour&,
                               bool over, bool down) override
    {
        auto r = btn.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (down ? Colours::neonDim : (over ? Colours::panelHi : Colours::panel));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (over ? Colours::neon : Colours::edge);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        if (over)
        {
            g.setColour (Colours::neon.withAlpha (0.08f));
            g.fillRoundedRectangle (r, 6.0f);
        }
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int,
                       juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (Colours::panel);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Colours::edge);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        // arrow
        auto arrowR = juce::Rectangle<float> ((float) w - 20.0f, 0, 16.0f, (float) h);
        juce::Path arrow;
        arrow.addTriangle (arrowR.getX() + 2, arrowR.getCentreY() - 3,
                           arrowR.getRight() - 2, arrowR.getCentreY() - 3,
                           arrowR.getCentreX(), arrowR.getCentreY() + 4);
        g.setColour (Colours::neon);
        g.fillPath (arrow);
    }
};

} // namespace woller
