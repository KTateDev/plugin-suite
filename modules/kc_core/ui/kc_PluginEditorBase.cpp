namespace kc
{

namespace Layout
{
    // All in design pixels.
    static const juce::Rectangle<float> faceplate { 18.0f, 18.0f, 944.0f, 588.0f };
    static constexpr float sidebarWidth = 40.0f;
    static constexpr float bevel = 5.0f;

    static juce::Rectangle<float> crane()     { return { faceplate.getX() + 50.0f,  faceplate.getY() + 5.0f,  60.0f, 94.0f }; }
    static juce::Rectangle<float> nameplate() { return { faceplate.getX() + 116.0f, faceplate.getY() + 16.0f, 280.0f, 58.0f }; }
    static juce::Rectangle<int>   presets()   { return { (int) faceplate.getRight() - 20 - 310, (int) faceplate.getY() + 18, 310, 60 }; }
    static float ruleY()                      { return faceplate.getY() + 102.0f; }
}

PluginEditorBase::PluginEditorBase (PluginProcessorBase& p, Style s)
    : juce::AudioProcessorEditor (p),
      lnf (s.palette),
      style (std::move (s)),
      processorBase (p),
      crane (style.palette),
      presetBar (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);

    addAndMakeVisible (face);
    face.addAndMakeVisible (crane);
    face.addAndMakeVisible (presetBar);
    crane.setBounds (Layout::crane().toNearestInt());
    presetBar.setBounds (Layout::presets());
}

PluginEditorBase::~PluginEditorBase()
{
    setLookAndFeel (nullptr);
}

void PluginEditorBase::finishSetup()
{
    // Read the saved size first: setting limits/size below triggers resized().
    const auto scale = processorBase.getUiScale();

    face.setBounds (0, 0, designWidth, designHeight);
    layoutContent (getContentArea());

    setResizable (true, true);
    setResizeLimits (juce::roundToInt (designWidth * 0.6), juce::roundToInt (designHeight * 0.6),
                     juce::roundToInt (designWidth * 1.8), juce::roundToInt (designHeight * 1.8));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    setSize (juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale));

    setupDone = true;
    resized();
}

void PluginEditorBase::addToFace (juce::Component& c)
{
    face.addAndMakeVisible (c);
}

juce::Rectangle<int> PluginEditorBase::getContentArea()
{
    const auto& f = Layout::faceplate;
    return juce::Rectangle<float>::leftTopRightBottom (f.getX() + 58.0f, Layout::ruleY() + 14.0f,
                                                       f.getRight() - 20.0f, f.getBottom() - 16.0f).toNearestInt();
}

void PluginEditorBase::paint (juce::Graphics& g)
{
    g.fillAll (Theme::chassisBot);
}

void PluginEditorBase::resized()
{
    if (! setupDone)
        return;

    const auto scale = (float) getWidth() / (float) designWidth;
    face.setTransform (juce::AffineTransform::scale (scale));
    processorBase.setUiScale (scale);
}

//==============================================================================
void PluginEditorBase::paintFace (juce::Graphics& g)
{
    paintChassis (g);

    const auto f = Layout::faceplate;

    // Recess and drop shadow under the raised faceplate
    g.setColour (juce::Colour (0xff07090d));
    g.fillRect (f.expanded (2.0f));
    juce::DropShadow (juce::Colours::black.withAlpha (0.5f), 12, { 3, 5 }).drawForRectangle (g, f.toNearestInt());

    // Cream faceplate
    g.setColour (Theme::cream);
    g.fillRect (f);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (f.toNearestInt());
        paintFaceArt (g, getContentArea().toFloat());
    }

    paintSidebar (g, f);

    // Header
    paintNameplate (g, Layout::nameplate());
    g.setColour (Theme::brass);
    Fonts::drawTracked (g, style.subtitle.toUpperCase(), Fonts::mono (12.0f),
                        Layout::nameplate().translated (0.0f, Layout::nameplate().getHeight() + 6.0f).withHeight (14.0f),
                        juce::Justification::centredLeft, 0.2f);

    const auto ruleX = f.getX() + Layout::sidebarWidth + 14.0f;
    g.setColour (Theme::ink);
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (ruleX, Layout::ruleY(), f.getRight() - 20.0f, Layout::ruleY() + 1.0f));
    g.setColour (Theme::brass);
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (ruleX, Layout::ruleY() + 3.0f, f.getRight() - 20.0f, Layout::ruleY() + 3.6f));

    g.setColour (Theme::brass);
    Fonts::drawTracked (g, "TYP A-1", Fonts::mono (9.0f),
                        { f.getRight() - 120.0f, f.getBottom() - 16.0f, 104.0f, 12.0f }, juce::Justification::centredRight, 0.18f);

    // Paper grain over the whole plate
    Paint::grain (g, f, 1.0f);

    // Bevel: light from the top-left
    const auto b = Layout::bevel;
    auto quad = [&] (juce::Point<float> a, juce::Point<float> b2, juce::Point<float> c, juce::Point<float> d, juce::Colour col)
    {
        juce::Path p;
        p.addQuadrilateral (a.x, a.y, b2.x, b2.y, c.x, c.y, d.x, d.y);
        g.setColour (col);
        g.fillPath (p);
    };
    quad (f.getTopLeft(), f.getTopRight(), f.getTopRight().translated (-b, b), f.getTopLeft().translated (b, b),
          juce::Colour (0x8cfffaf0));
    quad (f.getTopLeft(), f.getTopLeft().translated (b, b), f.getBottomLeft().translated (b, -b), f.getBottomLeft(),
          juce::Colour (0x4dfffaf0));
    quad (f.getTopRight(), f.getBottomRight(), f.getBottomRight().translated (-b, -b), f.getTopRight().translated (-b, b),
          juce::Colour (0x472a2418));
    quad (f.getBottomLeft(), f.getBottomRight(), f.getBottomRight().translated (-b, -b), f.getBottomLeft().translated (b, -b),
          juce::Colour (0x662a2418));
    g.setColour (Theme::brass.withAlpha (0.8f));
    g.drawRect (f.reduced (b), 0.6f);
}

void PluginEditorBase::paintChassis (juce::Graphics& g)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) designWidth, (float) designHeight);

    g.setGradientFill (juce::ColourGradient (Theme::chassisTop, 0, 0, Theme::chassisBot, r.getRight(), r.getBottom(), false));
    g.fillRect (r);

    // Brushed metal
    g.setColour (juce::Colours::white.withAlpha (0.022f));
    for (float y = 0; y < r.getBottom(); y += 2.0f)
        g.fillRect (0.0f, y, r.getWidth(), 1.0f);

    g.setColour (juce::Colour (0xff4a5168));
    g.drawRect (r.reduced (0.5f), 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawRect (r.reduced (2.5f), 1.0f);

    Paint::screw (g, { 9.5f, 9.5f },                                          6.6f, -0.61f);
    Paint::screw (g, { r.getRight() - 9.5f, 9.5f },                           6.6f, 0.35f);
    Paint::screw (g, { 9.5f, r.getBottom() - 9.5f },                          6.6f, 1.13f);
    Paint::screw (g, { r.getRight() - 9.5f, r.getBottom() - 9.5f },           6.6f, -0.26f);

    // Engraved brass maker's plate
    const auto plate = juce::Rectangle<float> (190.0f, 16.0f)
                           .withCentre ({ r.getCentreX(), (Layout::faceplate.getBottom() + r.getBottom()) * 0.5f + 1.0f });
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcdb07a), 0, plate.getY(), juce::Colour (0xff8f7343), 0, plate.getBottom(), false));
    g.fillRect (plate);
    g.setColour (juce::Colour (0xfff4e3b8));
    g.fillRect (plate.withHeight (0.8f));
    g.setColour (juce::Colour (0xff4c3a1c));
    g.fillRect (plate.withTop (plate.getBottom() - 0.8f));
    Paint::miniScrew (g, { plate.getX() + 7.0f, plate.getCentreY() }, 2.2f, 0.3f);
    Paint::miniScrew (g, { plate.getRight() - 7.0f, plate.getCentreY() }, 2.2f, -0.8f);
    g.setColour (Theme::brassInk);
    Fonts::drawTracked (g, "KOOLCRANE AUDIO", Fonts::heading (10.0f), plate, juce::Justification::centred, 0.3f);
}

void PluginEditorBase::paintSidebar (juce::Graphics& g, juce::Rectangle<float> f)
{
    const auto bar = f.withWidth (Layout::sidebarWidth);
    const auto accent = style.palette.accent;

    g.setColour (Theme::ink);
    g.fillRect (bar);
    g.setColour (Theme::brass);
    g.fillRect (bar.getRight(), bar.getY(), 1.0f, bar.getHeight());

    // Emblem: stacked bars and a half-lit disc
    const auto x = bar.getX() + 9.0f;
    g.setColour (accent);           g.fillRect (x, bar.getY() + 16.0f, 22.0f, 4.0f);
    g.setColour (Theme::brass);     g.fillRect (x, bar.getY() + 24.0f, 14.0f, 4.0f);
    g.setColour (Theme::cream);     g.fillRect (x, bar.getY() + 32.0f, 7.0f, 4.0f);

    const juce::Point<float> disc (bar.getCentreX(), bar.getY() + 60.0f);
    g.setColour (Theme::brass);
    g.drawEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (disc), 0.9f);
    juce::Path half;
    half.addPieSegment (juce::Rectangle<float> (18.0f, 18.0f).withCentre (disc),
                        -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, 0.0f);
    g.setColour (accent);
    g.fillPath (half);

    // Vertical type, reading bottom to top
    juce::Graphics::ScopedSaveState save (g);
    const juce::Point<float> origin (bar.getCentreX() + 6.0f, bar.getBottom() - 18.0f);
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, origin.x, origin.y));

    const auto brandFont = Fonts::heading (17.0f);
    const juce::Rectangle<float> brandArea (origin.x, origin.y - 17.0f, 200.0f, 20.0f);
    g.setColour (Theme::cream);
    Fonts::drawTracked (g, "KOOLCRANE", brandFont, brandArea, juce::Justification::centredLeft, 0.38f);

    const auto brandWidth = juce::GlyphArrangement::getStringWidth (brandFont, "KOOLCRANE") + 17.0f * 0.38f * 8.0f;
    g.setColour (Theme::brass);
    g.fillRect (origin.x + brandWidth + 14.0f, origin.y - 8.0f, 14.0f, 1.0f);

    g.setColour (accent);
    Fonts::drawTracked (g, style.name.toUpperCase(), brandFont,
                        brandArea.withX (origin.x + brandWidth + 42.0f), juce::Justification::centredLeft, 0.38f);
}

void PluginEditorBase::paintNameplate (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto R = r.getHeight() * 0.5f;

    // Bauhaus lozenge: two opposite corners rounded
    juce::Path plate;
    plate.startNewSubPath (r.getX(), r.getY());
    plate.lineTo (r.getRight() - R, r.getY());
    plate.addCentredArc (r.getRight() - R, r.getY() + R, R, R, 0.0f, 0.0f, juce::MathConstants<float>::halfPi);
    plate.lineTo (r.getRight(), r.getBottom());
    plate.lineTo (r.getX() + R, r.getBottom());
    plate.addCentredArc (r.getX() + R, r.getBottom() - R, R, R, 0.0f, juce::MathConstants<float>::pi,
                         juce::MathConstants<float>::pi * 1.5f);
    plate.closeSubPath();

    g.setColour (Theme::ink);
    g.fillPath (plate, juce::AffineTransform::translation (3.5f, 3.5f));
    g.setColour (Theme::paper);
    g.fillPath (plate);

    // Brass inlay lettering, debossed into the plate
    auto fontHeight = 44.0f;
    const auto tracking = 0.2f;
    juce::GlyphArrangement glyphs;
    auto layoutGlyphs = [&]
    {
        glyphs.clear();
        glyphs.addLineOfText (Fonts::heading (fontHeight), style.name.toUpperCase(), 0.0f, 0.0f);
        for (int i = 0; i < glyphs.getNumGlyphs(); ++i)
            glyphs.moveRangeOfGlyphs (i, 1, fontHeight * tracking * (float) i, 0.0f);
    };
    layoutGlyphs();
    while (glyphs.getBoundingBox (0, -1, false).getWidth() > r.getWidth() - R * 1.6f && fontHeight > 18.0f)
    {
        fontHeight -= 2.0f;
        layoutGlyphs();
    }

    juce::Path letters;
    glyphs.createPath (letters);
    const auto lb = letters.getBounds();
    letters.applyTransform (juce::AffineTransform::translation (r.getCentreX() - lb.getCentreX(), r.getCentreY() - lb.getCentreY()));
    const auto lb2 = letters.getBounds();

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillPath (letters, juce::AffineTransform::translation (-1.1f, -1.1f));
    g.setColour (juce::Colour (0xfffffaf0));
    g.fillPath (letters, juce::AffineTransform::translation (1.1f, 1.1f));
    g.setGradientFill (Paint::brassFoil (lb2.getY(), lb2.getBottom(), lb2.getCentreX()));
    g.fillPath (letters);
    g.setColour (Theme::brassDark.withAlpha (0.8f));
    g.strokePath (letters, juce::PathStrokeType (0.5f));

    // Frosted glass layer over the plate
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (plate);

        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.fillPath (plate);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.24f), 0, r.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), 0, r.getY() + r.getHeight() * 0.7f, false));
        g.fillPath (plate);
        Paint::grain (g, r, 0.45f);

        // Diagonal specular band
        juce::Path band;
        band.addQuadrilateral (r.getX() + r.getWidth() * 0.55f, r.getY(),
                               r.getX() + r.getWidth() * 0.68f, r.getY(),
                               r.getX() + r.getWidth() * 0.52f, r.getBottom(),
                               r.getX() + r.getWidth() * 0.39f, r.getBottom());
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillPath (band);

        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX(), r.getRight() - R);
    }

    g.setColour (Theme::ink);
    g.strokePath (plate, juce::PathStrokeType (1.3f));
    g.setColour (Theme::brass);
    g.strokePath (plate, juce::PathStrokeType (0.6f),
                  juce::AffineTransform::scale (0.95f, 0.84f, r.getCentreX(), r.getCentreY()));

    Paint::miniScrew (g, { r.getX() + 13.0f, r.getY() + 13.0f }, 3.2f, -0.4f);
    Paint::miniScrew (g, { r.getRight() - 13.0f, r.getBottom() - 13.0f }, 3.2f, 0.7f);
}

void PluginEditorBase::paintFaceArt (juce::Graphics& g, juce::Rectangle<float> c)
{
    const auto pal = style.palette;

    // Large disc, lower right, softly tinted with the accent
    const juce::Point<float> disc (c.getRight() - 120.0f, c.getBottom() - 70.0f);
    const auto R = 150.0f;
    auto circle = juce::Rectangle<float> (R * 2, R * 2).withCentre (disc);
    g.setColour (Theme::paper);
    g.fillEllipse (circle);
    g.setColour (pal.accent.withAlpha (0.06f));
    g.fillEllipse (circle);
    g.setColour (Theme::brass.withAlpha (0.9f));
    g.drawEllipse (circle, 0.7f);
    const float dash[] = { 1.0f, 4.0f };
    juce::Path dotted;
    dotted.addEllipse (circle.expanded (9.0f));
    juce::PathStrokeType (0.5f).createDashedStroke (dotted, dotted, dash, 2);
    g.fillPath (dotted);

    // Column, lower left (behind the sidebar edge)
    g.setColour (pal.secondary.withAlpha (0.07f));
    g.fillRect (c.getX() - 16.0f, c.getBottom() - 170.0f, 40.0f, 190.0f);

    // Construction line through the header
    g.setColour (Theme::ink.withAlpha (0.18f));
    const float dash2[] = { 4.0f, 4.0f };
    g.drawDashedLine ({ Layout::crane().getCentreX(), Layout::faceplate.getY(), Layout::crane().getCentreX(),
                        Layout::faceplate.getBottom() }, dash2, 2, 0.6f);
}

} // namespace kc
