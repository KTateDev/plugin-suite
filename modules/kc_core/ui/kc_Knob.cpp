namespace kc
{

Knob::Knob (juce::AudioProcessorValueTreeState& state,
            const juce::String& parameterID,
            const juce::String& caption,
            bool bipolar)
    : attachment (state, parameterID, slider)
{
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.getProperties().set ("kc_bipolar", bipolar);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f),
                                juce::degreesToRadians (495.0f),
                                true);

    if (auto* param = state.getParameter (parameterID))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

    label.setText (caption.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));

    addAndMakeVisible (label);
    addAndMakeVisible (slider);
}

void Knob::resized()
{
    auto area = getLocalBounds();
    label.setBounds (area.removeFromTop (18));
    slider.setBounds (area);
}

} // namespace kc
