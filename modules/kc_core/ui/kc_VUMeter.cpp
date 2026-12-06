namespace kc
{

static constexpr float vuMin = -20.0f, vuMax = 3.0f;

VUMeter::VUMeter (LevelMeterSource& s, const juce::String& l) : source (s), label (l)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

VUMeter::~VUMeter()
{
    stopTimer();
}

void VUMeter::timerCallback()
{
    const auto rms  = source.consumeRms();
    const auto peak = source.consumePeak();

    if (rms >= 0.0f)
    {
        const auto target = juce::jlimit (vuMin - 2.0f, vuMax + 1.0f,
                                          juce::Decibels::gainToDecibels (rms, -100.0f) - referenceDbfs);
        // ~300 ms VU ballistics at 30 fps
        constexpr float coeff = 0.36f;
        vu += (target - vu) * coeff;
    }
    else
    {
        vu += (vuMin - 2.0f - vu) * 0.2f;
    }

    if (peak > juce::Decibels::decibelsToGain (-1.0f))
        peakHoldFrames = 30;
    else if (peakHoldFrames > 0)
        --peakHoldFrames;

    repaint();
}

void VUMeter::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto accent = paletteOf (*this).accent;

    // Ink bezel and backlit face
    g.setColour (Theme::ink);
    g.fillRoundedRectangle (bounds, 5.0f);
    auto face = bounds.reduced (4.0f);
    {
        juce::ColourGradient light (accent.interpolatedWith (juce::Colours::white, 0.72f),
                                    face.getCentreX(), face.getBottom() - face.getHeight() * 0.1f,
                                    juce::Colour (0xffe3d3a8), face.getCentreX(), face.getY() - face.getHeight() * 0.4f, true);
        light.addColour (0.6, juce::Colour (0xfff3e7c6));
        g.setGradientFill (light);
        g.fillRoundedRectangle (face, 3.0f);
    }

    // Needle geometry: pivot sits just below the face
    const auto R = juce::jmin (face.getHeight() * 1.0f, face.getWidth() * 0.62f);
    const juce::Point<float> pivot (face.getCentreX(), face.getBottom() + R * 0.12f);
    auto angleFor = [] (float v) { return juce::degreesToRadians (-50.0f + (v - vuMin) / (vuMax - vuMin) * 100.0f); };

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (face.toNearestInt());

    // Red zone
    {
        juce::Path red;
        red.addCentredArc (pivot.x, pivot.y, R * 0.78f, R * 0.78f, 0.0f, angleFor (0.0f), angleFor (vuMax), true);
        g.setColour (Theme::hot);
        g.strokePath (red, juce::PathStrokeType (3.2f));
        juce::Path scale;
        scale.addCentredArc (pivot.x, pivot.y, R * 0.78f, R * 0.78f, 0.0f, angleFor (vuMin), angleFor (0.0f), true);
        g.setColour (Theme::ink);
        g.strokePath (scale, juce::PathStrokeType (0.9f));
    }

    // Ticks and numbers
    for (int mark : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const auto a = angleFor ((float) mark);
        const auto col = mark > 0 ? Theme::hot : Theme::ink;
        g.setColour (col);
        g.drawLine ({ pivot.getPointOnCircumference (R * 0.78f, a), pivot.getPointOnCircumference (R * 0.71f, a) }, 0.9f);

        if (mark == -20 || mark == -10 || mark == -5 || mark == -3 || mark == 0 || mark == 3)
        {
            const auto p = pivot.getPointOnCircumference (R * 0.88f, a);
            g.setFont (Fonts::body (juce::jmax (10.0f, R * 0.075f)));
            g.drawText ((mark > 0 ? "+" : "") + juce::String (mark),
                        juce::Rectangle<float> (30.0f, 14.0f).withCentre (p), juce::Justification::centred, false);
        }
    }

    g.setColour (Theme::ink);
    g.setFont (Fonts::heading (juce::jmax (14.0f, R * 0.12f)));
    g.drawText ("VU", juce::Rectangle<float> (60.0f, 20.0f).withCentre ({ pivot.x, pivot.y - R * 0.42f }),
                juce::Justification::centred, false);

    g.setColour (Theme::textDim);
    Fonts::drawTracked (g, label.toUpperCase(), Fonts::mono (10.0f),
                        face.reduced (7.0f, 5.0f).removeFromTop (11.0f), juce::Justification::left, 0.12f);

    // Peak lamp
    Paint::lamp (g, { face.getRight() - 11.0f, face.getY() + 10.0f }, 3.0f, Theme::hot, peakHoldFrames > 0);

    // Needle
    const auto needleAngle = angleFor (juce::jlimit (vuMin - 0.4f, vuMax + 0.6f, vu));
    g.setColour (Theme::ink.withAlpha (0.25f));
    g.drawLine ({ pivot.translated (1.5f, 0.0f), pivot.getPointOnCircumference (R * 0.84f, needleAngle).translated (1.5f, 1.5f) }, 1.2f);
    g.setColour (Theme::ink);
    g.drawLine ({ pivot, pivot.getPointOnCircumference (R * 0.84f, needleAngle) }, 1.2f);

    // Pivot cover + glass sheen
    g.setColour (Theme::ink);
    g.fillRect (face.withTop (face.getBottom() - 9.0f));
    Paint::miniScrew (g, { face.getCentreX(), face.getBottom() - 4.5f }, 3.0f, 0.4f);

    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.18f), face.getX(), face.getY(),
                                juce::Colours::white.withAlpha (0.0f), face.getX() + face.getWidth() * 0.45f,
                                face.getY() + face.getHeight() * 0.9f, false);
    g.setGradientFill (sheen);
    g.fillRect (face);
}

} // namespace kc
