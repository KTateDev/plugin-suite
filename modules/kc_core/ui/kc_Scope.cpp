namespace kc
{

static constexpr float bezel = 9.0f, tagHeight = 14.0f;

Scope::Scope (const juce::String& t) : tag (t) {}

juce::Rectangle<float> Scope::getGlassArea() const
{
    return getLocalBounds().toFloat().withTrimmedBottom (tagHeight * 0.5f).reduced (bezel);
}

void Scope::paint (juce::Graphics& g)
{
    const auto frame = getLocalBounds().toFloat().withTrimmedBottom (tagHeight * 0.5f);
    const auto accent = paletteOf (*this).accent;

    // Offset print shadow, bezel, brass trim
    g.setColour (Theme::ink.withAlpha (0.35f));
    g.fillRoundedRectangle (frame.translated (3.0f, 3.5f), 11.0f);
    g.setColour (Theme::ink);
    g.fillRoundedRectangle (frame, 11.0f);
    g.setColour (Theme::brass);
    g.drawRoundedRectangle (frame.reduced (3.5f), 8.5f, 0.8f);

    const auto glass = getGlassArea();
    g.setColour (Theme::glass);
    g.fillRoundedRectangle (glass, 4.0f);

    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addRoundedRectangle (glass, 4.0f);
        g.reduceClipRegion (clip);

        // Ambient glow behind everything
        Paint::halo (g, { glass.getCentreX() + glass.getWidth() * 0.08f, glass.getCentreY() },
                     glass.getWidth() * 0.5f, glass.getHeight() * 0.9f, accent, 0.20f);

        paintGlass (g, glass);

        // Glass reflection
        juce::Path sheen;
        sheen.startNewSubPath (glass.getX(), glass.getY());
        sheen.lineTo (glass.getX() + glass.getWidth() * 0.42f, glass.getY());
        sheen.lineTo (glass.getX() + glass.getWidth() * 0.18f, glass.getBottom());
        sheen.lineTo (glass.getX(), glass.getBottom());
        sheen.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.035f), glass.getX(), glass.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), glass.getX() + glass.getWidth() * 0.3f,
                                                 glass.getBottom(), false));
        g.fillPath (sheen);

        // Inner shadow at the top edge
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.5f), 0, glass.getY(),
                                                 juce::Colours::black.withAlpha (0.0f), 0, glass.getY() + 8.0f, false));
        g.fillRect (glass.withHeight (8.0f));
    }

    for (auto p : { glass.getTopLeft(), glass.getTopRight(), glass.getBottomLeft(), glass.getBottomRight() })
        Paint::miniScrew (g, p.translated (p.x < glass.getCentreX() ? 1.5f : -1.5f, p.y < glass.getCentreY() ? 1.5f : -1.5f), 2.8f);

    const auto tagW = juce::jmax (70.0f, (float) tag.length() * 9.0f + 22.0f);
    Paint::brassTag (g, juce::Rectangle<float> (tagW, tagHeight).withCentre ({ frame.getCentreX(), frame.getBottom() }), tag);
}

void Scope::drawGrid (juce::Graphics& g, juce::Rectangle<float> glass,
                      const std::vector<float>& xs, const std::vector<float>& ys, float dashedY)
{
    g.setColour (Theme::glassGrid);
    for (auto x : xs) g.drawVerticalLine (juce::roundToInt (x), glass.getY(), glass.getBottom());
    for (auto y : ys) g.drawHorizontalLine (juce::roundToInt (y), glass.getX(), glass.getRight());

    if (dashedY >= 0.0f)
    {
        g.setColour (juce::Colour (0xff3a4156));
        const float dash[] = { 3.0f, 4.0f };
        g.drawDashedLine ({ glass.getX(), dashedY, glass.getRight(), dashedY }, dash, 2, 0.8f);
    }
}

void Scope::axisLabel (juce::Graphics& g, const juce::String& text, juce::Point<float> p, juce::Justification j)
{
    g.setColour (juce::Colour (0xff646b7d));
    g.setFont (Fonts::mono (10.0f));
    g.drawText (text, juce::Rectangle<float> (48.0f, 12.0f).withCentre (p), j, false);
}

} // namespace kc
