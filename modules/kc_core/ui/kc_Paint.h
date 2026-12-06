#pragma once

namespace kc::Paint
{
    /** Shared, generated-once grain texture. */
    struct GrainTile
    {
        GrainTile();
        juce::Image image;
    };

    /** Fine paper grain, tiled over an area. Very low intensity by design. */
    void grain (juce::Graphics&, juce::Rectangle<float> area, float opacity = 1.0f);

    /** Soft radial glow ("light") in the given colour. */
    void halo (juce::Graphics&, juce::Point<float> centre, float radiusX, float radiusY,
               juce::Colour, float strength = 0.6f);

    /** Domed, slotted brass screw in a countersunk bezel. */
    void screw (juce::Graphics&, juce::Point<float> centre, float radius, float slotAngle);

    /** Small flush brass screw for plates and bezels. */
    void miniScrew (juce::Graphics&, juce::Point<float> centre, float radius, float slotAngle = -0.35f);

    /** Brass-framed glass well. Returns the glass area. */
    juce::Rectangle<float> glassWell (juce::Graphics&, juce::Rectangle<float> outer, float corner = 3.0f);

    /** Text lit from behind inside a glass well. */
    void litText (juce::Graphics&, const juce::String&, juce::Rectangle<float> area,
                  juce::Colour accent, float fontHeight, juce::Justification = juce::Justification::centred);

    /** Glowing trace line: layered strokes that read as light on glass. */
    void glowPath (juce::Graphics&, const juce::Path&, juce::Colour accent, float coreWidth = 1.6f);

    /** Gradient fill under a curve, fading toward the bottom of the area. */
    void fillUnder (juce::Graphics&, const juce::Path& curve, juce::Rectangle<float> area, juce::Colour accent);

    /** Engraved brass tag with text (e.g. under the scope). */
    void brassTag (juce::Graphics&, juce::Rectangle<float>, const juce::String&);

    /** Polished brass gradient across a vertical span (foil look). */
    juce::ColourGradient brassFoil (float top, float bottom, float x);

    /** Indicator lamp with jewel bezel. */
    void lamp (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour accent, bool on);
}
