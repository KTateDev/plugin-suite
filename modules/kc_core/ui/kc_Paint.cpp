namespace kc::Paint
{

static juce::Image makeGrainTile()
{
    constexpr int size = 192;
    juce::Image img (juce::Image::ARGB, size, size, true);
    juce::Random rng (0x6b636e);

    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x)
        {
            const auto r = rng.nextFloat();
            if (r > 0.55f)
            {
                const auto alpha = (r - 0.55f) / 0.45f * 0.10f;
                img.setPixelAt (x, y, juce::Colour::fromFloatRGBA (0.12f, 0.10f, 0.07f, alpha));
            }
        }

    return img;
}

GrainTile::GrainTile() : image (makeGrainTile()) {}

void grain (juce::Graphics& g, juce::Rectangle<float> area, float opacity)
{
    juce::SharedResourcePointer<GrainTile> tile;

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (area.toNearestInt());
    g.setTiledImageFill (tile->image, 0, 0, opacity);
    g.fillRect (area);
}

void halo (juce::Graphics& g, juce::Point<float> centre, float rx, float ry, juce::Colour c, float strength)
{
    if (rx <= 0.0f || ry <= 0.0f)
        return;

    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (1.0f, ry / rx, centre.x, centre.y));

    juce::ColourGradient grad (c.withAlpha (strength), centre.x, centre.y,
                               c.withAlpha (0.0f), centre.x + rx, centre.y, true);
    grad.addColour (0.6, c.withAlpha (strength * 0.25f));
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (rx * 2.0f, rx * 2.0f).withCentre (centre));
}

void screw (juce::Graphics& g, juce::Point<float> c, float r, float slotAngle)
{
    auto circle = [&] (float radius) { return juce::Rectangle<float> (radius * 2, radius * 2).withCentre (c); };

    // Countersink shadow
    g.setColour (juce::Colour (0xff05070b));
    g.fillEllipse (circle (r * 1.12f));

    // Brass bezel ring
    juce::ColourGradient bezel (juce::Colour (0xffd9c08a), c.x - r, c.y - r,
                                juce::Colour (0xff4c3a1c), c.x + r, c.y + r, false);
    bezel.addColour (0.5, juce::Colour (0xff8d7040));
    g.setGradientFill (bezel);
    g.fillEllipse (circle (r));

    g.setColour (juce::Colour (0xff2a2010));
    g.fillEllipse (circle (r * 0.82f));

    // Domed head
    juce::ColourGradient dome (Theme::brassLight, c.x - r * 0.35f, c.y - r * 0.4f,
                               Theme::brassDark, c.x + r * 0.6f, c.y + r * 0.7f, true);
    dome.addColour (0.45, Theme::brassMid);
    g.setGradientFill (dome);
    g.fillEllipse (circle (r * 0.76f));

    // Machining rings
    g.setColour (juce::Colour (0x66fff3d6));
    g.drawEllipse (circle (r * 0.52f), 0.4f);

    // Slot
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::rotation (slotAngle, c.x, c.y));
    const auto slotW = r * 1.45f, slotH = juce::jmax (1.0f, r * 0.24f);
    g.setColour (juce::Colour (0xff2c210d));
    g.fillRect (juce::Rectangle<float> (slotW, slotH).withCentre (c));
    g.setColour (juce::Colour (0xaaf1dca8));
    g.fillRect (juce::Rectangle<float> (c.x - slotW * 0.5f, c.y + slotH * 0.5f, slotW, slotH * 0.35f));

    // Specular glint
    g.setColour (juce::Colour (0x8cfffaf0));
    g.fillEllipse (juce::Rectangle<float> (r * 0.5f, r * 0.3f).withCentre ({ c.x - r * 0.25f, c.y - r * 0.32f }));
}

void miniScrew (juce::Graphics& g, juce::Point<float> c, float r, float slotAngle)
{
    juce::ColourGradient dome (Theme::brassLight, c.x - r * 0.4f, c.y - r * 0.4f,
                               Theme::brassDark, c.x + r, c.y + r, true);
    g.setGradientFill (dome);
    g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c));

    const auto dx = std::cos (slotAngle) * r * 0.75f, dy = std::sin (slotAngle) * r * 0.75f;
    g.setColour (Theme::brassInk);
    g.drawLine (c.x - dx, c.y - dy, c.x + dx, c.y + dy, juce::jmax (0.6f, r * 0.28f));
}

juce::Rectangle<float> glassWell (juce::Graphics& g, juce::Rectangle<float> outer, float corner)
{
    g.setColour (Theme::brass);
    g.drawRoundedRectangle (outer.reduced (0.5f), corner + 1.0f, 0.7f);

    auto inner = outer.reduced (2.5f);
    g.setColour (Theme::glass);
    g.fillRoundedRectangle (inner, corner);

    // Recess shadow along the top edge
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRect (inner.withHeight (1.5f).reduced (corner * 0.5f, 0.0f));
    return inner;
}

void litText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
              juce::Colour accent, float fontHeight, juce::Justification just)
{
    const auto font = Fonts::mono (fontHeight);
    const auto textW = juce::GlyphArrangement::getStringWidth (font, text);

    auto centreX = area.getCentreX();
    if (just.testFlags (juce::Justification::left))  centreX = area.getX() + textW * 0.5f;
    if (just.testFlags (juce::Justification::right)) centreX = area.getRight() - textW * 0.5f;

    halo (g, { centreX, area.getCentreY() }, textW * 0.5f + 8.0f, fontHeight * 0.95f, accent, 0.5f);

    g.setFont (font);
    g.setColour (Theme::lit (accent));
    g.drawText (text, area, just, false);
}

void glowPath (juce::Graphics& g, const juce::Path& path, juce::Colour accent, float coreWidth)
{
    const juce::PathStrokeType::JointStyle joint = juce::PathStrokeType::curved;
    const juce::PathStrokeType::EndCapStyle cap  = juce::PathStrokeType::rounded;

    g.setColour (accent.withAlpha (0.10f));
    g.strokePath (path, juce::PathStrokeType (coreWidth * 7.0f, joint, cap));
    g.setColour (accent.withAlpha (0.22f));
    g.strokePath (path, juce::PathStrokeType (coreWidth * 4.0f, joint, cap));
    g.setColour (accent.withAlpha (0.55f));
    g.strokePath (path, juce::PathStrokeType (coreWidth * 2.0f, joint, cap));
    g.setColour (Theme::lite);
    g.strokePath (path, juce::PathStrokeType (coreWidth, joint, cap));
}

void fillUnder (juce::Graphics& g, const juce::Path& curve, juce::Rectangle<float> area, juce::Colour accent)
{
    auto fill = curve;
    fill.lineTo (area.getRight(), area.getBottom());
    fill.lineTo (area.getX(), area.getBottom());
    fill.closeSubPath();

    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.42f), 0.0f, area.getY(),
                                             accent.withAlpha (0.0f), 0.0f, area.getBottom(), false));
    g.fillPath (fill);
}

juce::ColourGradient brassFoil (float top, float bottom, float x)
{
    juce::ColourGradient grad (juce::Colour (0xfff7e7bf), x, top, juce::Colour (0xff8a6a33), x, bottom, false);
    grad.addColour (0.28, juce::Colour (0xffd6b779));
    grad.addColour (0.50, juce::Colour (0xff9c7a3f));
    grad.addColour (0.62, juce::Colour (0xffc9a865));
    grad.addColour (0.85, juce::Colour (0xfff1dcaa));
    return grad;
}

void brassTag (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcdb07a), 0, r.getY(),
                                             juce::Colour (0xff8f7343), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 1.5f);
    g.setColour (juce::Colour (0xfff4e3b8));
    g.fillRect (r.withHeight (0.8f).reduced (1.5f, 0));
    g.setColour (Theme::brassInk);
    Fonts::drawTracked (g, text, Fonts::heading (r.getHeight() * 0.62f), r, juce::Justification::centred, 0.25f);
}

void lamp (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour accent, bool on)
{
    if (on)
        halo (g, c, r * 2.8f, r * 2.8f, accent, 0.65f);

    g.setColour (Theme::brass);
    g.drawEllipse (juce::Rectangle<float> (r * 2.6f, r * 2.6f).withCentre (c), 1.0f);

    juce::ColourGradient lens (on ? juce::Colour (0xfffff7e8) : juce::Colour (0xff6a6658),
                               c.x - r * 0.3f, c.y - r * 0.4f,
                               on ? accent : juce::Colour (0xff2c2a24), c.x + r, c.y + r, true);
    if (on)
        lens.addColour (0.35, Theme::lit (accent, 0.3f));
    g.setGradientFill (lens);
    g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c));
}

} // namespace kc::Paint
