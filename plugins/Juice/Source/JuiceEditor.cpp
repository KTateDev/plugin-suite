#include "JuiceEditor.h"

using namespace kc;

JuiceScope::JuiceScope (JuiceProcessor& p) : Scope ("TRANSFER CURVE"), processor (p)
{
    startTimerHz (30);
}

JuiceScope::~JuiceScope()
{
    stopTimer();
}

void JuiceScope::timerCallback()
{
    const auto l = processor.consumeDriveLevel();
    level = l > level ? l : level + (l - level) * 0.15f;
    repaint();
}

void JuiceScope::paintGlass (juce::Graphics& g, juce::Rectangle<float> glass)
{
    const auto accent = paletteOf (*this).accent;
    auto& state = processor.getState();
    const auto m = (Juice::Mode) juce::roundToInt (state.getRawParameterValue (JuiceID::mode)->load());
    const auto drv = juce::Decibels::decibelsToGain (state.getRawParameterValue (JuiceID::drive)->load());

    auto plot = glass.reduced (20.0f, 16.0f);
    const auto range = 1.25f;
    auto xFor = [&] (float v) { return juce::jmap (v, -range, range, plot.getX(), plot.getRight()); };
    auto yFor = [&] (float v) { return juce::jmap (v, -range, range, plot.getBottom(), plot.getY()); };

    std::vector<float> xs, ys;
    for (float v : { -1.0f, -0.5f, 0.5f, 1.0f }) { xs.push_back (xFor (v)); ys.push_back (yFor (v)); }
    drawGrid (g, glass, xs, ys, yFor (0.0f));
    g.setColour (Theme::glassGrid);
    g.drawVerticalLine (juce::roundToInt (xFor (0.0f)), glass.getY(), glass.getBottom());

    // Clean reference line
    g.setColour (juce::Colour (0xff3a4156));
    const float dash[] = { 3.0f, 4.0f };
    g.drawDashedLine ({ xFor (-range), yFor (-range), xFor (range), yFor (range) }, dash, 2, 0.8f);

    // Normalise the curve so its loudest point sits at +/-1 (shape, not level)
    float peak = 0.0f;
    for (float x = -1.0f; x <= 1.0f; x += 0.02f)
        peak = juce::jmax (peak, std::abs (Juice::shape (m, x * drv)));
    const auto norm = peak > 0.0f ? 1.0f / peak : 1.0f;

    juce::Path curve;
    for (float x = -1.0f; x <= 1.0001f; x += 0.01f)
    {
        const juce::Point<float> pt (xFor (x), yFor (Juice::shape (m, x * drv) * norm));
        if (x <= -1.0f) curve.startNewSubPath (pt);
        else            curve.lineTo (pt);
    }
    Paint::glowPath (g, curve, accent, 1.8f);

    // Live input dot on the positive side
    const auto in = juce::jlimit (0.0f, 1.0f, level / juce::jmax (0.001f, drv));
    if (in > 0.01f)
    {
        const juce::Point<float> pt (xFor (in), yFor (Juice::shape (m, in * drv) * norm));
        Paint::halo (g, pt, 20.0f, 20.0f, accent, 0.7f);
        g.setColour (Theme::lite);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (pt));
    }

    g.setColour (Theme::brass);
    g.setFont (Fonts::mono (11.0f));
    const juce::StringArray describe { "TAPE  /  SOFT, ROUNDED HIGHS", "TUBE  /  EVEN HARMONICS", "XFMR  /  HEAVY LOW END", "FUZZ  /  SQUARED OFF" };
    g.drawText (describe[(int) m], juce::Rectangle<float> (plot.getX(), plot.getY(), 260.0f, 14.0f), juce::Justification::centredLeft, false);
    axisLabel (g, "IN", { plot.getRight() - 10.0f, yFor (0.0f) + 9.0f });
    axisLabel (g, "OUT", { xFor (0.0f) + 16.0f, plot.getY() + 6.0f });
}

//==============================================================================
JuiceEditor::JuiceEditor (JuiceProcessor& p)
    : PluginEditorBase (p, { "JUICE", "Harmonic Saturator", Theme::juice }),
      scope (p),
      modeTabs (Juice::modeNames),
      drive  (p.getState(), JuiceID::drive,  "Drive", Knob::Size::big),
      tone   (p.getState(), JuiceID::tone,   "Tone",  Knob::Size::normal, true),
      mix    (p.getState(), JuiceID::mix,    "Mix"),
      output (p.getState(), JuiceID::output, "Output", Knob::Size::small, true),
      autoGain (p.getState(), JuiceID::autoGain, "Auto Gain"),
      bypass   (p.getState(), CommonParamID::bypass, "Bypass"),
      inMeter  (p.getInputMeter(),  "Input"),
      outMeter (p.getOutputMeter(), "Output")
{
    for (auto* c : std::initializer_list<juce::Component*> { &scope, &modeTabs, &drive, &tone, &mix, &output,
                                                             &autoGain, &bypass, &inMeter, &outMeter })
        addToFace (*c);

    if (auto* modeParam = p.getState().getParameter (JuiceID::mode))
        modeTabs.bind (*modeParam, &p.getUndoManager());

    finishSetup();
}

void JuiceEditor::layoutContent (juce::Rectangle<int> area)
{
    auto right = area.removeFromRight (240);
    area.removeFromRight (20);

    // Left: modes on top, then the scope beside the big drive knob, then tone/mix
    modeTabs.setBounds (area.removeFromTop (30));
    area.removeFromTop (14);

    auto top = area.removeFromTop (226);
    const auto big = Knob::preferredSize (Knob::Size::big);
    drive.setBounds (top.removeFromRight (big.x + 30).withSizeKeepingCentre (big.x, big.y));
    top.removeFromRight (10);
    scope.setBounds (top);

    area.removeFromTop (16);
    const auto ks = Knob::preferredSize (Knob::Size::normal);
    auto row = area.removeFromTop (ks.y);
    tone.setBounds (row.removeFromLeft (row.getWidth() / 2).withSizeKeepingCentre (ks.x, ks.y));
    mix.setBounds (row.withSizeKeepingCentre (ks.x, ks.y));

    // Right column
    const auto vuH = 104;
    inMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (10);
    outMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (12);

    const auto small = Knob::preferredSize (Knob::Size::small);
    output.setBounds (right.removeFromTop (small.y).withSizeKeepingCentre (small.x, small.y));
    right.removeFromTop (10);

    const auto sw = Switch::preferredSize();
    auto switches = right.removeFromTop (sw.y);
    autoGain.setBounds (switches.removeFromLeft (switches.getWidth() / 2).withSizeKeepingCentre (sw.x, sw.y));
    bypass.setBounds (switches.withSizeKeepingCentre (sw.x, sw.y));
}
