namespace kc
{

LookAndFeel::LookAndFeel (juce::Colour accentColour)
    : accent (accentColour)
{
    setColour (juce::ResizableWindow::backgroundColourId, Theme::background);

    setColour (juce::Slider::rotarySliderFillColourId,    accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, Theme::knobTrack);
    setColour (juce::Slider::thumbColourId,               Theme::text);
    setColour (juce::Slider::textBoxTextColourId,         Theme::text);
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,    accent.withAlpha (0.4f));

    setColour (juce::Label::textColourId,                 Theme::textDim);
    setColour (juce::TextEditor::textColourId,            Theme::text);
    setColour (juce::TextEditor::backgroundColourId,      Theme::panel);
    setColour (juce::TextEditor::highlightColourId,       accent.withAlpha (0.4f));
    setColour (juce::CaretComponent::caretColourId,       accent);

    setColour (juce::ToggleButton::textColourId,          Theme::text);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                    float sliderPos, float rotaryStartAngle,
                                    float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds    = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const auto radius    = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre    = bounds.getCentre();
    const auto lineW     = juce::jmax (2.0f, radius * 0.12f);
    const auto arcRadius = radius - lineW * 0.5f;
    const auto toAngle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const juce::PathStrokeType stroke (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Background track
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (track, stroke);

    // Value arc. Bipolar knobs (pan, gain) fill from 12 o'clock.
    const bool bipolar   = static_cast<bool> (slider.getProperties().getWithDefault ("kc_bipolar", false));
    const auto fromAngle = bipolar ? (rotaryStartAngle + rotaryEndAngle) * 0.5f : rotaryStartAngle;

    if (std::abs (toAngle - fromAngle) > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             juce::jmin (fromAngle, toAngle), juce::jmax (fromAngle, toAngle), true);

        auto fill = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (! slider.isEnabled())
            fill = fill.withSaturation (0.0f).withAlpha (0.5f);

        g.setColour (fill);
        g.strokePath (value, stroke);
    }

    // Knob body
    const auto bodyRadius = arcRadius - lineW * 1.6f;
    const auto body       = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);

    g.setColour (Theme::knobBody);
    g.fillEllipse (body);
    g.setColour (Theme::outline);
    g.drawEllipse (body, 1.0f);

    // Pointer
    const auto tip   = centre.getPointOnCircumference (bodyRadius * 0.85f, toAngle);
    const auto inner = centre.getPointOnCircumference (bodyRadius * 0.30f, toAngle);
    g.setColour (slider.findColour (juce::Slider::thumbColourId));
    g.drawLine ({ inner, tip }, juce::jmax (1.5f, lineW * 0.55f));
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                    bool isHighlighted, bool isDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on     = button.getToggleState();

    auto fill = on ? accent : Theme::panel;
    if (isDown)             fill = fill.darker (0.2f);
    else if (isHighlighted) fill = fill.brighter (0.08f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, Theme::cornerRadius);

    g.setColour (on ? accent.darker (0.3f) : Theme::outline);
    g.drawRoundedRectangle (bounds, Theme::cornerRadius, 1.0f);

    g.setColour (on ? Theme::background : Theme::text);
    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

} // namespace kc
