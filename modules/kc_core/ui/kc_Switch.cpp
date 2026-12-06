namespace kc
{

Switch::Switch (const juce::String& label) : juce::ToggleButton (label)
{
    setClickingTogglesState (true);
}

Switch::Switch (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID, const juce::String& label)
    : Switch (label)
{
    bind (state, parameterID);
}

void Switch::bind (juce::AudioProcessorValueTreeState& state, const juce::String& parameterID)
{
    attachment.reset();
    if (state.getParameter (parameterID) != nullptr)
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, parameterID, *this);
}

void Switch::paintButton (juce::Graphics& g, bool isHighlighted, bool)
{
    const auto r = getLocalBounds().toFloat();
    const auto accent = paletteOf (*this).accent;
    const bool on = getToggleState();
    const auto cx = r.getCentreX();

    // Lamp
    Paint::lamp (g, { cx, r.getY() + 12.0f }, 4.6f, accent, on);

    // Hex nut
    const juce::Point<float> c (cx, r.getY() + 44.0f);
    juce::Path nut;
    nut.addPolygon (c, 8, 9.5f, juce::MathConstants<float>::pi / 8.0f);
    juce::ColourGradient brass (Theme::brassLight, c.x - 6, c.y - 7, Theme::brassDark, c.x + 8, c.y + 9, false);
    brass.addColour (0.5, Theme::brassMid);
    g.setGradientFill (brass);
    g.fillPath (nut);
    g.setColour (Theme::brassInk.withAlpha (0.6f));
    g.strokePath (nut, juce::PathStrokeType (0.6f));
    g.setColour (juce::Colour (0xff2a2010));
    g.fillEllipse (juce::Rectangle<float> (10.5f, 10.5f).withCentre (c));

    // Bat handle: up = on, down = off
    const auto dir = on ? -1.0f : 1.0f;
    const auto len = 19.0f;
    juce::Path lever;
    lever.startNewSubPath (c.x - 2.8f, c.y);
    lever.lineTo (c.x + 2.8f, c.y);
    lever.lineTo (c.x + 1.8f, c.y + dir * len);
    lever.lineTo (c.x - 1.8f, c.y + dir * len);
    lever.closeSubPath();
    lever.addEllipse (juce::Rectangle<float> (7.4f, 7.4f).withCentre ({ c.x, c.y + dir * (len + 1.0f) }));

    juce::ColourGradient chrome (juce::Colour (0xff8a8f9c), c.x - 4, c.y, juce::Colour (0xff6c717d), c.x + 4, c.y, false);
    chrome.addColour (0.45, juce::Colour (0xfff2f3f5));
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillPath (lever, juce::AffineTransform::translation (1.2f, 1.6f));
    g.setGradientFill (chrome);
    g.fillPath (lever);

    // Label
    g.setColour (Theme::ink.withAlpha (isHighlighted ? 1.0f : 0.9f));
    Fonts::drawTracked (g, getButtonText().toUpperCase(), Fonts::heading (12.5f),
                        r.withTop (r.getBottom() - 18.0f), juce::Justification::centred, 0.1f);
}

} // namespace kc
