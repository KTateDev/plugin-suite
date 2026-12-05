namespace kc
{

PluginProcessorBase::PluginProcessorBase (ParameterLayout layout)
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", addCommonParameters (std::move (layout)))
{
    bypassValue = apvts.getRawParameterValue (CommonParamID::bypass);
    jassert (bypassValue != nullptr);
}

PluginProcessorBase::ParameterLayout PluginProcessorBase::addCommonParameters (ParameterLayout layout)
{
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { CommonParamID::bypass, 1 },
                                                            "Bypass",
                                                            false));
    return layout;
}

bool PluginProcessorBase::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

const juce::String PluginProcessorBase::getName() const
{
    return JucePlugin_Name;
}

void PluginProcessorBase::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessorBase::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorParameter* PluginProcessorBase::getBypassParameter() const
{
    return apvts.getParameter (CommonParamID::bypass);
}

} // namespace kc
