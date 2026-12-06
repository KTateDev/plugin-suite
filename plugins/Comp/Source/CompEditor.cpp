#include "CompEditor.h"

using namespace kc;

static constexpr float axisMin = -60.0f, axisMax = 0.0f;

CompScope::CompScope (CompProcessor& p) : Scope (juce::String::fromUTF8 ("TRANSFER \xc2\xb7 GR")), processor (p)
{
    startTimerHz (30);
}

CompScope::~CompScope()
{
    stopTimer();
}

void CompScope::timerCallback()
{
    const auto gr = processor.consumeGainReduction();
    const auto level = processor.consumeDetectorLevel();

    // Fast attack, slow fall for readability
    grDisplay = gr < grDisplay ? gr : grDisplay + (gr - grDisplay) * 0.15f;
    levelDisplay = level > levelDisplay ? level : levelDisplay + (level - levelDisplay) * 0.2f;
    repaint();
}

void CompScope::paintGlass (juce::Graphics& g, juce::Rectangle<float> glass)
{
    const auto accent = paletteOf (*this).accent;
    auto& state = processor.getState();
    auto value = [&] (const char* id) { return state.getRawParameterValue (id)->load(); };

    const auto thresh = value (CompID::threshold);
    const auto ratioV = value (CompID::ratio);
    auto kneeV = value (CompID::knee);
    if (juce::roundToInt (value (CompID::mode)) == (int) Comp::Mode::opto)
        kneeV = juce::jmax (kneeV, 9.0f);
    auto makeupDb = value (CompID::makeup);
    if (value (CompID::autoGain) > 0.5f)
        makeupDb += Comp::autoMakeup (thresh, ratioV);

    // Plot area: square-ish region on the left, GR bar on the right
    auto plot = glass.reduced (14.0f, 12.0f);
    auto grBar = plot.removeFromRight (34.0f);
    plot.removeFromRight (18.0f);

    auto xFor = [&] (float db) { return juce::jmap (db, axisMin, axisMax, plot.getX(), plot.getRight()); };
    auto yFor = [&] (float db) { return juce::jmap (juce::jlimit (axisMin - 6.0f, axisMax + 12.0f, db), axisMin, axisMax, plot.getBottom(), plot.getY()); };

    std::vector<float> xs, ys;
    for (float d = -50.0f; d < 0.0f; d += 10.0f) { xs.push_back (xFor (d)); ys.push_back (yFor (d)); }
    drawGrid (g, glass.withRight (plot.getRight() + 9.0f), xs, ys);

    // Unity line
    g.setColour (juce::Colour (0xff3a4156));
    const float dash[] = { 3.0f, 4.0f };
    g.drawDashedLine ({ xFor (axisMin), yFor (axisMin), xFor (axisMax), yFor (axisMax) }, dash, 2, 0.8f);

    // Threshold marker
    g.setColour (Theme::brass.withAlpha (0.7f));
    g.drawDashedLine ({ xFor (thresh), plot.getY(), xFor (thresh), plot.getBottom() }, dash, 2, 0.8f);

    // Transfer curve
    juce::Path curve;
    for (float in = axisMin; in <= axisMax + 0.01f; in += 0.5f)
    {
        const auto out = in + Comp::gainReduction (in, thresh, ratioV, kneeV) + makeupDb;
        const auto pt = juce::Point<float> (xFor (in), yFor (out));
        if (in <= axisMin) curve.startNewSubPath (pt);
        else               curve.lineTo (pt);
    }

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (plot.expanded (2.0f).toNearestInt());
        Paint::fillUnder (g, curve, plot, accent);
        Paint::glowPath (g, curve, accent, 1.6f);
    }

    // Live input dot riding the curve
    if (levelDisplay > axisMin)
    {
        const auto in = juce::jmin (levelDisplay, axisMax);
        const auto pt = juce::Point<float> (xFor (in), yFor (in + Comp::gainReduction (in, thresh, ratioV, kneeV) + makeupDb));
        Paint::halo (g, pt, 18.0f, 18.0f, accent, 0.7f);
        g.setColour (Theme::lite);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (pt));
    }

    // Gain reduction bar (0 to -24 dB, top down)
    g.setColour (Theme::glassGrid);
    g.drawRect (grBar, 0.8f);
    const auto grNorm = juce::jlimit (0.0f, 1.0f, -grDisplay / 24.0f);
    if (grNorm > 0.001f)
    {
        const auto fill = grBar.reduced (2.0f).withHeight ((grBar.getHeight() - 4.0f) * grNorm);
        Paint::halo (g, fill.getCentre(), fill.getWidth() * 1.2f, fill.getHeight() * 0.7f + 8.0f, accent, 0.45f);
        g.setColour (accent);
        g.fillRect (fill);
    }
    for (float d : { -6.0f, -12.0f, -18.0f })
    {
        const auto y = grBar.getY() + grBar.getHeight() * (-d / 24.0f);
        g.setColour (Theme::glassText);
        g.drawHorizontalLine (juce::roundToInt (y), grBar.getX() - 4.0f, grBar.getX());
        axisLabel (g, juce::String ((int) d), { grBar.getX() - 16.0f, y });
    }

    // Readouts
    Paint::litText (g, "GR " + juce::String (grDisplay, 1), { plot.getX() + 6.0f, plot.getY() + 2.0f, 110.0f, 18.0f },
                    accent, 14.0f, juce::Justification::left);
    g.setColour (Theme::brass);
    g.setFont (Fonts::mono (11.0f));
    g.drawText ("THRESH " + Params::db (thresh, 0), juce::Rectangle<float> (xFor (thresh) + 6.0f, plot.getBottom() - 30.0f, 140.0f, 14.0f),
                juce::Justification::centredLeft, false);

    for (float d : { -48.0f, -36.0f, -24.0f, -12.0f })
        axisLabel (g, juce::String ((int) d), { xFor (d), plot.getBottom() + 4.0f });
}

//==============================================================================
CompEditor::CompEditor (CompProcessor& p)
    : PluginEditorBase (p, { "COMP", "Bus Compressor", Theme::comp }),
      scope (p),
      modeTabs (Comp::modeNames),
      threshold (p.getState(), CompID::threshold, "Thresh"),
      ratio     (p.getState(), CompID::ratio,     "Ratio"),
      attack    (p.getState(), CompID::attack,    "Attack"),
      release   (p.getState(), CompID::release,   "Release"),
      knee      (p.getState(), CompID::knee,      "Knee",   Knob::Size::small),
      makeup    (p.getState(), CompID::makeup,    "Makeup", Knob::Size::small, true),
      mix       (p.getState(), CompID::mix,       "Mix",    Knob::Size::small),
      scFreq    (p.getState(), CompID::scFreq,    "SC HPF", Knob::Size::small),
      scOn      (p.getState(), CompID::scOn,      "SC Filter"),
      autoGain  (p.getState(), CompID::autoGain,  "Auto Gain"),
      bypass    (p.getState(), CommonParamID::bypass, "Bypass"),
      inMeter   (p.getInputMeter(),  "Input"),
      outMeter  (p.getOutputMeter(), "Output")
{
    for (auto* c : std::initializer_list<juce::Component*> { &scope, &modeTabs, &threshold, &ratio, &attack, &release, &knee,
                                                             &makeup, &mix, &scFreq, &scOn, &autoGain, &bypass, &inMeter, &outMeter })
        addToFace (*c);

    if (auto* modeParam = p.getState().getParameter (CompID::mode))
        modeTabs.bind (*modeParam, &p.getUndoManager());

    finishSetup();
}

void CompEditor::layoutContent (juce::Rectangle<int> area)
{
    auto right = area.removeFromRight (240);
    area.removeFromRight (20);

    scope.setBounds (area.removeFromTop (226));
    area.removeFromTop (14);
    modeTabs.setBounds (area.removeFromTop (30));
    area.removeFromTop (12);

    const auto ks = Knob::preferredSize (Knob::Size::normal);
    const auto small = Knob::preferredSize (Knob::Size::small);
    auto row = area.removeFromTop (ks.y);
    for (auto* k : { &threshold, &ratio, &attack, &release })
        k->setBounds (row.removeFromLeft (ks.x + 10).withSizeKeepingCentre (ks.x, ks.y));
    knee.setBounds (row.withSizeKeepingCentre (small.x, small.y).translated (0, 20));

    // Right column
    const auto vuH = 104;
    inMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (10);
    outMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (10);

    auto smalls = right.removeFromTop (small.y);
    const auto sw3 = smalls.getWidth() / 3;
    for (auto* k : { &makeup, &mix, &scFreq })
        k->setBounds (smalls.removeFromLeft (sw3).withSizeKeepingCentre (small.x, small.y));

    right.removeFromTop (8);
    const auto sw = Switch::preferredSize();
    auto switches = right.removeFromTop (sw.y);
    for (auto* s : { &scOn, &autoGain, &bypass })
        s->setBounds (switches.removeFromLeft (sw3).withSizeKeepingCentre (sw.x, sw.y));
}
