namespace kc
{

Header::Header (const juce::String& name)
    : pluginName (name)
{
}

void Header::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    g.setColour (Theme::panel);
    g.fillRect (area);
    g.setColour (Theme::outline);
    g.drawHorizontalLine (getHeight() - 1, 0.0f, area.getWidth());

    area = area.reduced (14.0f, 0.0f);

    // TODO: replace with the crane logo image once artwork is final.
    g.setColour (Theme::textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText (juce::String (JucePlugin_Manufacturer).toUpperCase(), area, juce::Justification::centredLeft);

    const auto* lnf = dynamic_cast<const kc::LookAndFeel*> (&getLookAndFeel());
    g.setColour (lnf != nullptr ? lnf->getAccent() : Theme::text);
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    g.drawText (pluginName.toUpperCase(), area, juce::Justification::centredRight);
}

} // namespace kc
