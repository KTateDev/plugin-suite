namespace kc
{

LookAndFeel::LookAndFeel (Palette p) : palette (p)
{
    setColour (juce::ResizableWindow::backgroundColourId, Theme::chassisBot);
    setColour (juce::PopupMenu::backgroundColourId,            Theme::ink);
    setColour (juce::PopupMenu::textColourId,                  Theme::lite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, palette.accent);
    setColour (juce::PopupMenu::highlightedTextColourId,       Theme::ink);
    setColour (juce::TextEditor::backgroundColourId,           Theme::glass);
    setColour (juce::TextEditor::textColourId,                 Theme::lite);
    setColour (juce::TextEditor::outlineColourId,              Theme::brass);
    setColour (juce::TextEditor::focusedOutlineColourId,       palette.accent);
    setColour (juce::CaretComponent::caretColourId,            palette.accent);
}

Palette paletteOf (const juce::Component& c)
{
    if (auto* lnf = dynamic_cast<const LookAndFeel*> (&c.getLookAndFeel()))
        return lnf->getPalette();
    return Theme::gain;
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                    float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto c = bounds.getCentre();
    const auto R = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.0f;
    const auto size = (KnobSize) (int) slider.getProperties().getWithDefault ("kc_size", 1);
    const bool bipolar = (bool) slider.getProperties().getWithDefault ("kc_bipolar", false);
    const bool enabled = slider.isEnabled();
    const auto angle = startAngle + pos * (endAngle - startAngle);

    auto at = [c] (float radius, float a) { return c.getPointOnCircumference (radius, a); };

    const bool numerals   = size != KnobSize::small;
    const auto numH       = R * 0.17f;
    const auto tickOuter  = numerals ? R - numH * 1.45f : R;
    const auto tickMinor  = tickOuter - R * 0.07f;
    const auto tickMajor  = tickOuter - R * 0.12f;
    const auto arcR       = tickMajor - R * 0.06f;
    const auto bodyR      = arcR - R * 0.10f;

    // Scale: ticks and numerals 0-10, engraved on the faceplate
    for (int i = 0; i <= 10; ++i)
    {
        const auto a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const bool major = i % 5 == 0;
        g.setColour (Theme::ink.withAlpha (enabled ? 1.0f : 0.4f));
        g.drawLine ({ at (tickOuter, a), at (major ? tickMajor : tickMinor, a) }, major ? 1.2f : 0.7f);

        if (numerals && i % 2 == 0)
        {
            g.setColour (Theme::textDim);
            g.setFont (Fonts::body (numH));
            const auto p = at (R - numH * 0.55f, a);
            g.drawText (juce::String (i), juce::Rectangle<float> (numH * 2.0f, numH * 1.2f).withCentre (p),
                        juce::Justification::centred, false);
        }
    }

    // Value arc
    const auto accent = enabled ? palette.accent : Theme::paperLine;
    const auto arcW = juce::jmax (1.8f, R * 0.045f);
    const auto from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (bodyR * 2.05f, bodyR * 2.05f).withCentre (c.translated (bodyR * 0.08f, bodyR * 0.13f)));

    // Fluted bakelite skirt
    constexpr int flutes = 22;
    g.setColour (juce::Colour (0xff13161f));
    for (int i = 0; i < flutes; ++i)
    {
        const auto p = at (bodyR - 1.0f, juce::MathConstants<float>::twoPi * (float) i / (float) flutes);
        g.fillEllipse (juce::Rectangle<float> (bodyR * 0.32f, bodyR * 0.32f).withCentre (p));
    }

    juce::ColourGradient bake (juce::Colour (0xff3d4356), c.x - bodyR * 0.3f, c.y - bodyR * 0.45f,
                               juce::Colour (0xff090b11), c.x + bodyR * 0.8f, c.y + bodyR, true);
    bake.addColour (0.5, juce::Colour (0xff1d2130));
    g.setGradientFill (bake);
    g.fillEllipse (juce::Rectangle<float> (bodyR * 2.0f - 1.0f, bodyR * 2.0f - 1.0f).withCentre (c));

    // Machined brass cap
    const auto capR = bodyR * 0.46f;
    juce::ColourGradient cap (Theme::brassLight, c.x - capR * 0.4f, c.y - capR * 0.5f,
                              juce::Colour (0xff76592b), c.x + capR, c.y + capR, true);
    cap.addColour (0.5, Theme::brassMid);
    g.setGradientFill (cap);
    g.fillEllipse (juce::Rectangle<float> (capR * 2, capR * 2).withCentre (c));
    g.setColour (juce::Colour (0x99fff3d6));
    g.drawEllipse (juce::Rectangle<float> (capR * 1.48f, capR * 1.48f).withCentre (c), 0.4f);
    g.setColour (juce::Colour (0x995a4522));
    g.drawEllipse (juce::Rectangle<float> (capR * 0.95f, capR * 0.95f).withCentre (c), 0.4f);

    // Pointer inlay
    g.setColour (enabled ? Theme::cream : Theme::paperLine);
    g.drawLine ({ at (capR * 1.12f, angle), at (bodyR - bodyR * 0.14f, angle) }, juce::jmax (2.0f, bodyR * 0.1f));
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (Theme::ink);
    g.setColour (Theme::brass);
    g.drawRect (0, 0, width, height, 1);
}

void LookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                     bool isSeparator, bool isActive, bool isHighlighted,
                                     bool isTicked, bool, const juce::String& text,
                                     const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (Theme::brass.withAlpha (0.5f));
        g.fillRect (area.reduced (10, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    auto r = area.toFloat();
    if (isHighlighted && isActive)
    {
        g.setColour (palette.accent);
        g.fillRect (r);
    }

    if (isTicked)
        Paint::lamp (g, { r.getX() + 12.0f, r.getCentreY() }, 3.0f, palette.accent, true);

    g.setColour (isHighlighted ? Theme::ink : Theme::lite.withAlpha (isActive ? 1.0f : 0.4f));
    g.setFont (getPopupMenuFont());
    g.drawText (text, r.withTrimmedLeft (24.0f), juce::Justification::centredLeft, true);
}

juce::Font LookAndFeel::getPopupMenuFont()
{
    return Fonts::heading (15.0f);
}

void LookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& text)
{
    g.setColour (Theme::brass);
    Fonts::drawTracked (g, text, Fonts::mono (11.0f), area.toFloat().reduced (12.0f, 0.0f),
                        juce::Justification::bottomLeft, 0.2f);
}

void LookAndFeel::fillTextEditorBackground (juce::Graphics& g, int width, int height, juce::TextEditor& editor)
{
    g.setColour (editor.findColour (juce::TextEditor::backgroundColourId));
    g.fillRect (0, 0, width, height);
}

} // namespace kc
