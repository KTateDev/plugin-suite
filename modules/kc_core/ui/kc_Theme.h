#pragma once

namespace kc
{

/** Each plugin's identity: its "light" colour and a supporting colour. */
struct Palette
{
    juce::Colour accent;
    juce::Colour secondary;
};

namespace Theme
{
    // Materials -------------------------------------------------------------
    // Cream paper faceplate
    inline const juce::Colour cream      { 0xffefe9dc };
    inline const juce::Colour paper      { 0xffe5ddcc };
    inline const juce::Colour paperLine  { 0xffd0c6b3 };
    // Ink (print colour) and glass (live display wells)
    inline const juce::Colour ink        { 0xff1c2130 };
    inline const juce::Colour glass      { 0xff10141e };
    inline const juce::Colour glassGrid  { 0xff232938 };
    inline const juce::Colour glassText  { 0xff7d8496 };
    inline const juce::Colour lite       { 0xfff6f1e6 };
    // Brass trim
    inline const juce::Colour brass      { 0xffa88a55 };
    inline const juce::Colour brassLight { 0xfff3e2b8 };
    inline const juce::Colour brassMid   { 0xffc3a266 };
    inline const juce::Colour brassDark  { 0xff6e5428 };
    inline const juce::Colour brassInk   { 0xff3b2c12 };
    // Text on paper
    inline const juce::Colour textDim    { 0xff776f61 };
    // Chassis
    inline const juce::Colour chassisTop { 0xff2b3043 };
    inline const juce::Colour chassisBot { 0xff0e1118 };
    // Meter danger
    inline const juce::Colour hot        { 0xffb8412f };

    // Plugin palettes -------------------------------------------------------
    inline const Palette gain  { juce::Colour (0xff7fa39a), juce::Colour (0xffc99a3f) };
    inline const Palette eq    { juce::Colour (0xff6a93b8), juce::Colour (0xffc99a3f) };
    inline const Palette comp  { juce::Colour (0xffd9784f), juce::Colour (0xff6a93b8) };
    inline const Palette juice { juce::Colour (0xffe0a54c), juce::Colour (0xff6a93b8) };

    /** Lightens a colour toward white, used for "lit" text inside glass. */
    inline juce::Colour lit (juce::Colour c, float amount = 0.45f)
    {
        return c.interpolatedWith (juce::Colours::white, amount);
    }
}

} // namespace kc
