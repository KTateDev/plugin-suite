namespace kc
{

CraneLogo::CraneLogo (Palette p) : palette (p)
{
    setInterceptsMouseClicks (false, false);
}

void CraneLogo::paint (juce::Graphics& g)
{
    draw (g, getLocalBounds().toFloat(), palette);
}

void CraneLogo::draw (juce::Graphics& g, juce::Rectangle<float> area, Palette pal)
{
    // Artwork is authored in a 78 x 152 box (origin shifted so nothing is negative).
    const juce::Rectangle<float> art (0.0f, 0.0f, 78.0f, 152.0f);
    const auto t = juce::RectanglePlacement (juce::RectanglePlacement::centred)
                       .getTransformToFit (art, area);

    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (t);

    const auto ink = Theme::ink, cream = Theme::cream;
    constexpr float ox = 6.0f, oy = 17.0f; // shift from the original sketch coordinates
    auto P = [&] (float x, float y) { return juce::Point<float> (x + ox, y + oy); };
    const float outline = 2.0f;

    // Tail feathers (behind the body)
    juce::Path tail;
    tail.startNewSubPath (P (14, 96));
    tail.quadraticTo (P (2, 112), P (-2, 132));
    tail.quadraticTo (P (10, 116), P (20, 104));
    tail.closeSubPath();
    tail.startNewSubPath (P (22, 98));
    tail.quadraticTo (P (14, 114), P (12, 128));
    tail.quadraticTo (P (22, 116), P (28, 102));
    tail.closeSubPath();
    g.setColour (ink);
    g.fillPath (tail);

    // Crest
    juce::Path crest;
    crest.startNewSubPath (P (14, -8));
    crest.quadraticTo (P (26, -16), P (34, -6));
    crest.quadraticTo (P (26, -8), P (22, 0));
    crest.closeSubPath();
    g.setColour (pal.secondary);
    g.fillPath (crest);

    // Neck (cream with an ink stripe)
    const juce::Rectangle<float> neck (P (25, 26).x, P (25, 26).y, 10.0f, 36.0f);
    g.setColour (cream);
    g.fillRect (neck);
    g.setColour (ink);
    g.fillRect (neck.withWidth (4.0f));
    g.drawRect (neck, 1.6f);

    // Head
    const auto headC = P (30, 14);
    const auto head  = juce::Rectangle<float> (26.0f, 26.0f).withCentre (headC);
    g.setColour (cream);
    g.fillEllipse (head);
    g.setColour (ink);
    g.drawEllipse (head, outline);

    // Eye dot (the red sun in the original art)
    g.setColour (pal.accent);
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (P (26, 14)));

    // Beak
    juce::Path beak;
    beak.addTriangle (P (42, 13), P (72, 18), P (42, 19.5f));
    g.setColour (ink);
    g.fillPath (beak);

    // Round shades
    g.fillEllipse (juce::Rectangle<float> (8.4f, 8.4f).withCentre (P (37.5f, 12)));
    g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (P (46, 12)));
    g.setColour (Theme::lite.withAlpha (0.8f));
    g.fillEllipse (juce::Rectangle<float> (2.0f, 2.0f).withCentre (P (36, 10.5f)));

    // Raised leg (ink, behind)
    juce::Path raised;
    raised.startNewSubPath (P (34, 98));
    raised.lineTo (P (22, 112));
    raised.lineTo (P (40, 118));
    raised.lineTo (P (44, 128));
    g.strokePath (raised, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Body
    juce::Path body;
    body.startNewSubPath (P (10, 60));
    body.lineTo (P (42, 60));
    body.quadraticTo (P (50, 60), P (50, 68));
    body.lineTo (P (50, 90));
    body.quadraticTo (P (50, 98), P (42, 98));
    body.lineTo (P (18, 98));
    body.quadraticTo (P (2, 98), P (-4, 120));
    body.quadraticTo (P (0, 80), P (10, 60));
    body.closeSubPath();
    g.setColour (pal.accent);
    g.fillPath (body);

    // Wing (ink block across the body)
    juce::Path wing;
    wing.startNewSubPath (P (12, 72));
    wing.lineTo (P (32, 66));
    wing.lineTo (P (30, 92));
    wing.lineTo (P (8, 102));
    wing.closeSubPath();
    g.setColour (ink.withAlpha (0.88f));
    g.fillPath (wing);

    g.setColour (ink);
    g.strokePath (body, juce::PathStrokeType (outline));

    // Standing leg + foot
    g.setColour (pal.secondary);
    g.fillRect (juce::Rectangle<float> (P (26, 98).x, P (26, 98).y, 7.0f, 32.0f));
    g.fillRoundedRectangle (juce::Rectangle<float> (P (17, 128).x, P (17, 128).y, 25.0f, 5.0f), 2.0f);

    // Vintage print grain over the artwork only
    juce::Path silhouette;
    silhouette.addEllipse (head);
    silhouette.addRectangle (neck);
    silhouette.addPath (body);
    silhouette.addPath (crest);
    g.reduceClipRegion (silhouette);
    g.addTransform (t.inverted());
    Paint::grain (g, area, 1.0f);
}

} // namespace kc
