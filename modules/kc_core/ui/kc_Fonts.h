#pragma once

namespace kc
{

/** The suite's embedded typefaces (Jost + Space Mono, both SIL OFL). */
struct FontSet
{
    FontSet();

    juce::Typeface::Ptr medium, book, mono;
};

namespace Fonts
{
    /** Geometric sans, medium weight: labels, titles. */
    juce::Font heading (float height);
    /** Geometric sans, regular weight. */
    juce::Font body (float height);
    /** Monospace: numeric readouts. */
    juce::Font mono (float height);

    /** Draws text with extra letter spacing (tracking), the engraved-label look. */
    void drawTracked (juce::Graphics&, const juce::String& text, const juce::Font& font,
                      juce::Rectangle<float> area, juce::Justification, float trackingEm);
}

} // namespace kc
