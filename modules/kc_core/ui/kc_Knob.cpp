namespace kc
{

Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& parameterID,
            const juce::String& captionText, Size sz, bool bipolar)
    : state (s), size (sz)
{
    slider.getProperties().set ("kc_size", (int) size);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setVelocityBasedMode (false);
    slider.setMouseDragSensitivity (220);
    slider.onValueChange = [this] { repaint (wellArea.toNearestInt().expanded (2)); };
    addAndMakeVisible (slider);

    bind (parameterID, captionText, bipolar);
}

void Knob::bind (const juce::String& parameterID, const juce::String& captionText, bool bipolar)
{
    attachment.reset();
    caption = captionText;
    slider.getProperties().set ("kc_bipolar", bipolar);

    if (auto* param = state.getParameter (parameterID))
    {
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, parameterID, slider);
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }

    repaint();
}

juce::Point<int> Knob::preferredSize (Size s)
{
    switch (s)
    {
        case Size::small: return { 76, 112 };
        case Size::big:   return { 148, 190 };
        case Size::normal:
        default:          return { 112, 158 };
    }
}

void Knob::resized()
{
    auto r = getLocalBounds().toFloat();
    labelArea = r.removeFromTop (18.0f);
    wellArea  = r.removeFromBottom (24.0f).withSizeKeepingCentre (juce::jmin (r.getWidth(), 86.0f), 24.0f);
    r.removeFromBottom (2.0f);
    slider.setBounds (r.toNearestInt());
}

void Knob::paint (juce::Graphics& g)
{
    const auto alpha = isEnabled() ? 1.0f : 0.45f;
    const auto accent = paletteOf (*this).accent;

    g.setColour (Theme::ink.withAlpha (alpha));
    Fonts::drawTracked (g, caption.toUpperCase(), Fonts::heading (size == Size::small ? 13.0f : 14.5f),
                        labelArea, juce::Justification::centred, 0.18f);

    auto glass = Paint::glassWell (g, wellArea, 3.0f);
    const auto text = slider.getTextFromValue (slider.getValue());
    Paint::litText (g, text, glass.reduced (4.0f, 0.0f), isEnabled() ? accent : Theme::glassText,
                    size == Size::small ? 14.0f : 16.0f);
}

} // namespace kc
