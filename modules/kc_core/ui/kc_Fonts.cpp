namespace kc
{

FontSet::FontSet()
{
    medium = juce::Typeface::createSystemTypefaceFor (KcAssets::JostMedium_ttf,       (size_t) KcAssets::JostMedium_ttfSize);
    book   = juce::Typeface::createSystemTypefaceFor (KcAssets::JostBook_ttf,         (size_t) KcAssets::JostBook_ttfSize);
    mono   = juce::Typeface::createSystemTypefaceFor (KcAssets::SpaceMonoRegular_ttf, (size_t) KcAssets::SpaceMonoRegular_ttfSize);
}

namespace Fonts
{
    static juce::Font make (juce::Typeface::Ptr FontSet::* which, float height)
    {
        juce::SharedResourcePointer<FontSet> fonts;
        return juce::Font (juce::FontOptions ((*fonts).*which).withHeight (height));
    }

    juce::Font heading (float height) { return make (&FontSet::medium, height); }
    juce::Font body    (float height) { return make (&FontSet::book,   height); }
    juce::Font mono    (float height) { return make (&FontSet::mono,   height); }

    void drawTracked (juce::Graphics& g, const juce::String& text, const juce::Font& font,
                      juce::Rectangle<float> area, juce::Justification justification, float trackingEm)
    {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);

        // Spread glyphs apart by the tracking amount.
        const auto extra = font.getHeight() * trackingEm;
        for (int i = 0; i < glyphs.getNumGlyphs(); ++i)
            glyphs.moveRangeOfGlyphs (i, 1, extra * (float) i, 0.0f);

        auto bounds = glyphs.getBoundingBox (0, -1, true);
        const auto target = bounds.withPosition (0, 0);

        auto placed = justification.appliedToRectangle (target, area);
        glyphs.moveRangeOfGlyphs (0, -1, placed.getX() - bounds.getX(), placed.getY() - bounds.getY());
        glyphs.draw (g);
    }
}

} // namespace kc
