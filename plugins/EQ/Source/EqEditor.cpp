#include "EqEditor.h"

using namespace kc;

static constexpr float minFreq = 20.0f, maxFreq = 20000.0f;

//==============================================================================
EqScope::EqScope (EqProcessor& p) : Scope ("ANALYZER"), processor (p)
{
    startTimerHz (30);
}

EqScope::~EqScope()
{
    stopTimer();
}

void EqScope::timerCallback()
{
    processor.getAnalyzer().process();
    repaint();
}

float EqScope::xForFreq (float f) const
{
    const auto g = getGlassArea();
    return g.getX() + g.getWidth() * std::log (f / minFreq) / std::log (maxFreq / minFreq);
}

float EqScope::freqForX (float x) const
{
    const auto g = getGlassArea();
    return minFreq * std::pow (maxFreq / minFreq, juce::jlimit (0.0f, 1.0f, (x - g.getX()) / g.getWidth()));
}

float EqScope::yForDb (float db) const
{
    const auto g = getGlassArea().reduced (0.0f, 14.0f);
    return juce::jmap (db, maxDb, minDb, g.getY(), g.getBottom());
}

float EqScope::dbForY (float y) const
{
    const auto g = getGlassArea().reduced (0.0f, 14.0f);
    return juce::jlimit (minDb, maxDb, juce::jmap (y, g.getY(), g.getBottom(), maxDb, minDb));
}

juce::Point<float> EqScope::nodePosition (int band) const
{
    const auto s = processor.getBandSettings (band);
    return { xForFreq (s.freq), yForDb (Eq::isCut (band) ? 0.0f : s.gainDb) };
}

int EqScope::bandAt (juce::Point<float> p) const
{
    int best = -1;
    float bestDist = 14.0f;
    for (int b = 0; b < Eq::numBands; ++b)
    {
        const auto d = nodePosition (b).getDistanceFrom (p);
        if (d < bestDist) { bestDist = d; best = b; }
    }
    return best;
}

void EqScope::setParam (const juce::String& id, float value)
{
    if (auto* param = processor.getState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void EqScope::mouseDown (const juce::MouseEvent& e)
{
    dragging = bandAt (e.position);
    if (dragging < 0)
        return;

    selected = dragging;
    if (onBandSelected) onBandSelected (selected);

    for (auto* what : { "freq", "gain", "on" })
        if (auto* param = processor.getState().getParameter (Eq::id (dragging, what)))
            param->beginChangeGesture();

    setParam (Eq::id (dragging, "on"), 1.0f);
}

void EqScope::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;

    setParam (Eq::id (dragging, "freq"), freqForX (e.position.x));
    if (! Eq::isCut (dragging))
        setParam (Eq::id (dragging, "gain"), dbForY (e.position.y));
}

void EqScope::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0)
        return;

    for (auto* what : { "freq", "gain", "on" })
        if (auto* param = processor.getState().getParameter (Eq::id (dragging, what)))
            param->endChangeGesture();
    dragging = -1;
}

void EqScope::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Double-click a node to switch its band on/off
    const auto band = bandAt (e.position);
    if (band < 0)
        return;

    if (auto* param = processor.getState().getParameter (Eq::id (band, "on")))
        param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
}

void EqScope::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    // Wheel adjusts Q (or slope) of the selected band
    const auto band = selected;
    if (Eq::isCut (band))
    {
        if (auto* param = processor.getState().getParameter (Eq::id (band, "slope")))
        {
            const auto steps = wheel.deltaY > 0 ? 1.0f : -1.0f;
            const auto current = param->convertFrom0to1 (param->getValue());
            param->setValueNotifyingHost (param->convertTo0to1 (juce::jlimit (0.0f, 2.0f, current + steps)));
        }
        return;
    }

    if (auto* param = processor.getState().getParameter (Eq::id (band, "q")))
        param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, param->getValue() + wheel.deltaY * 0.15f));
}

void EqScope::paintGlass (juce::Graphics& g, juce::Rectangle<float> glass)
{
    const auto accent = paletteOf (*this).accent;
    auto& analyzer = processor.getAnalyzer();
    const auto sr = analyzer.getSampleRate();

    // Grid
    std::vector<float> xs, ys;
    for (float f : { 30.0f, 100.0f, 300.0f, 1000.0f, 3000.0f, 10000.0f })
        xs.push_back (xForFreq (f));
    for (float d : { -12.0f, -6.0f, 6.0f, 12.0f })
        ys.push_back (yForDb (d));
    drawGrid (g, glass, xs, ys, yForDb (0.0f));

    // Spectrum haze (output), scaled so -72..0 dBFS spans the glass
    spectrumPath.clear();
    const auto step = 3.0f;
    for (float x = glass.getX(); x <= glass.getRight(); x += step)
    {
        const auto f = freqForX (x);
        // +4.5 dB/oct tilt so the analyzer reads flat for typical music
        const auto level = analyzer.getLevelAt (f) + 4.5f * std::log2 (f / 1000.0f);
        const auto y = juce::jmap (juce::jlimit (-78.0f, 6.0f, level), -78.0f, 6.0f, glass.getBottom(), glass.getY() + 6.0f);
        if (x <= glass.getX()) spectrumPath.startNewSubPath (x, y);
        else                   spectrumPath.lineTo (x, y);
    }
    {
        auto fill = spectrumPath;
        fill.lineTo (glass.getRight(), glass.getBottom());
        fill.lineTo (glass.getX(), glass.getBottom());
        fill.closeSubPath();
        g.setColour (Theme::lite.withAlpha (0.07f));
        g.fillPath (fill);
        g.setColour (Theme::lite.withAlpha (0.18f));
        g.strokePath (spectrumPath, juce::PathStrokeType (1.0f));
    }

    // Combined EQ response
    std::array<Eq::BandSettings, Eq::numBands> settings;
    std::array<std::array<BiquadCoeffs, Eq::maxStages>, Eq::numBands> coeffs;
    std::array<int, Eq::numBands> stages {};
    for (int b = 0; b < Eq::numBands; ++b)
    {
        settings[(size_t) b] = processor.getBandSettings (b);
        stages[(size_t) b] = Eq::design (b, settings[(size_t) b], sr, coeffs[(size_t) b]);
    }

    juce::Path curve;
    for (float x = glass.getX(); x <= glass.getRight() + 0.5f; x += 2.0f)
    {
        const auto f = (double) freqForX (x);
        double mag = 1.0;
        for (int b = 0; b < Eq::numBands; ++b)
        {
            if (! settings[(size_t) b].on) continue;
            for (int s = 0; s < stages[(size_t) b]; ++s)
                mag *= coeffs[(size_t) b][(size_t) s].magnitude (f, sr);
        }
        const auto y = yForDb ((float) juce::Decibels::gainToDecibels (mag, -60.0));
        if (x <= glass.getX()) curve.startNewSubPath (x, y);
        else                   curve.lineTo (x, y);
    }

    Paint::fillUnder (g, curve, glass, accent);
    Paint::glowPath (g, curve, accent, 1.6f);

    // Band nodes
    for (int b = 0; b < Eq::numBands; ++b)
    {
        const auto p = nodePosition (b);
        const bool on = settings[(size_t) b].on;
        const bool sel = b == selected;

        if (sel)
            Paint::halo (g, p, 22.0f, 22.0f, accent, 0.55f);

        const auto r = juce::Rectangle<float> (18.0f, 18.0f).withCentre (p);
        g.setColour (sel ? accent : Theme::glass);
        g.fillEllipse (r);
        g.setColour (on ? Theme::lite : Theme::glassText);
        g.drawEllipse (r, 1.3f);
        g.setFont (Fonts::heading (Eq::isCut (b) ? 10.0f : 12.0f));
        g.drawText (Eq::bandLabel (b), r, juce::Justification::centred, false);
    }

    // Brass callout for the selected band
    {
        const auto s = settings[(size_t) selected];
        const auto p = nodePosition (selected);
        const bool flip = p.x > glass.getRight() - 170.0f;
        const auto dir = flip ? -1.0f : 1.0f;
        const juce::Point<float> elbow (p.x + dir * 22.0f, p.y - 20.0f), end (p.x + dir * 40.0f, p.y - 20.0f);
        const auto labelY = juce::jlimit (glass.getY() + 4.0f, glass.getBottom() - 34.0f, end.y - 14.0f);

        g.setColour (Theme::brass);
        g.drawLine ({ p.translated (dir * 9.0f, -7.0f), elbow }, 0.9f);
        g.drawLine ({ elbow, end }, 0.9f);

        const auto title = Eq::isCut (selected) ? (selected == 0 ? juce::String ("LOW CUT") : juce::String ("HIGH CUT"))
                                                : "BAND " + juce::String (selected) + "  " + Eq::typeNames[s.type].toUpperCase();
        const auto detail = Params::hz (s.freq, 0) + (Eq::isCut (selected) ? "  " + Eq::slopeNames[s.slope]
                                                                           : "  " + Params::db (s.gainDb, 0) + "  Q " + juce::String (s.q, 2));
        const auto x = flip ? end.x - 160.0f : end.x + 4.0f;
        const auto just = flip ? juce::Justification::centredRight : juce::Justification::centredLeft;
        g.setFont (Fonts::mono (11.0f));
        g.drawText (title, juce::Rectangle<float> (x, labelY, 156.0f, 14.0f), just, false);
        g.setColour (juce::Colour (0xffb9b2a4));
        g.drawText (detail, juce::Rectangle<float> (x, labelY + 14.0f, 156.0f, 14.0f), just, false);
    }

    // Axis labels
    const juce::StringArray fl { "30", "100", "300", "1k", "3k", "10k" };
    for (int i = 0; i < (int) xs.size(); ++i)
        axisLabel (g, fl[i], { xs[(size_t) i], glass.getBottom() - 8.0f });
    for (float d : { -12.0f, 12.0f })
        axisLabel (g, (d > 0 ? "+" : "") + juce::String ((int) d), { glass.getX() + 16.0f, yForDb (d) - 7.0f });
}

//==============================================================================
EqEditor::EqEditor (EqProcessor& p)
    : PluginEditorBase (p, { "EQ", "Parametric Equalizer", Theme::eq }),
      eq (p),
      scope (p),
      bandTabs ({ "LC", "1", "2", "3", "4", "HC" }),
      typeTabs ({ "BELL", "LO SHELF", "HI SHELF" }),
      freqKnob (p.getState(), Eq::id (2, "freq"), "Freq"),
      gainKnob (p.getState(), Eq::id (2, "gain"), "Gain", Knob::Size::normal, true),
      qKnob    (p.getState(), Eq::id (2, "q"),    "Q"),
      outputKnob (p.getState(), EqProcessor::outputID, "Output", Knob::Size::small, true),
      bandOn (p.getState(), Eq::id (2, "on"), "Band On"),
      bypass (p.getState(), CommonParamID::bypass, "Bypass"),
      inMeter  (p.getInputMeter(),  "Input"),
      outMeter (p.getOutputMeter(), "Output")
{
    for (auto* c : std::initializer_list<juce::Component*> { &scope, &bandTabs, &typeTabs, &freqKnob, &gainKnob, &qKnob,
                                                             &outputKnob, &bandOn, &bypass, &inMeter, &outMeter })
        addToFace (*c);

    bandTabs.onChange = [this] (int band) { selectBand (band); };
    scope.onBandSelected = [this] (int band) { selectBand (band); };

    selectBand (2);
    finishSetup();
}

void EqEditor::selectBand (int band)
{
    selectedBand = band;
    bandTabs.setSelected (band, juce::dontSendNotification);
    scope.setSelectedBand (band);

    auto& state = eq.getState();
    freqKnob.bind (Eq::id (band, "freq"), "Freq");
    bandOn.bind (state, Eq::id (band, "on"));

    if (Eq::isCut (band))
    {
        qKnob.bind (Eq::id (band, "slope"), "Slope");
        gainKnob.setEnabled (false);
        typeTabs.unbind();
        typeTabs.setVisible (false);
    }
    else
    {
        gainKnob.setEnabled (true);
        gainKnob.bind (Eq::id (band, "gain"), "Gain", true);
        qKnob.bind (Eq::id (band, "q"), "Q");
        typeTabs.setVisible (true);
        if (auto* typeParam = state.getParameter (Eq::id (band, "type")))
            typeTabs.bind (*typeParam, &eq.getUndoManager());
    }
}

void EqEditor::layoutContent (juce::Rectangle<int> area)
{
    auto right = area.removeFromRight (234);
    area.removeFromRight (26);

    // Left column: scope, band tabs, band controls
    scope.setBounds (area.removeFromTop (226));
    area.removeFromTop (14);
    bandTabs.setBounds (area.removeFromTop (30));
    area.removeFromTop (12);

    const auto ks = Knob::preferredSize (Knob::Size::normal);
    auto row = area.removeFromTop (ks.y);
    for (auto* k : { &freqKnob, &gainKnob, &qKnob })
        k->setBounds (row.removeFromLeft (ks.x + 8).withSizeKeepingCentre (ks.x, ks.y));
    row.removeFromLeft (16);
    typeTabs.setBounds (row.withSizeKeepingCentre (row.getWidth(), 30).translated (0, -6));

    // Right column: meters, switches, output
    const auto vuH = 104;
    inMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (10);
    outMeter.setBounds (right.removeFromTop (vuH));
    right.removeFromTop (14);

    const auto sw = Switch::preferredSize();
    auto switches = right.removeFromTop (sw.y);
    bandOn.setBounds (switches.removeFromLeft (switches.getWidth() / 2).withSizeKeepingCentre (sw.x, sw.y));
    bypass.setBounds (switches.withSizeKeepingCentre (sw.x, sw.y));

    const auto small = Knob::preferredSize (Knob::Size::small);
    outputKnob.setBounds (right.withSizeKeepingCentre (small.x, small.y));
}
