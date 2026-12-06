namespace kc
{

static const juce::Identifier presetProperty { "kcPreset" };
static const juce::Identifier presetNameProperty { "kcPresetName" };
static const juce::Identifier uiScaleProperty { "kcUiScale" };

PluginProcessorBase::PluginProcessorBase (ParameterLayout layout, std::vector<FactoryPreset> factoryPresets)
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMETERS", addCommonParameters (std::move (layout))),
      presets (std::move (factoryPresets))
{
    bypassValue = apvts.getRawParameterValue (CommonParamID::bypass);
    jassert (bypassValue != nullptr);

    apvts.state.setProperty (presetProperty, -1, nullptr);
    addListener (this);
}

PluginProcessorBase::~PluginProcessorBase()
{
    removeListener (this);
}

PluginProcessorBase::ParameterLayout PluginProcessorBase::addCommonParameters (ParameterLayout layout)
{
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { CommonParamID::bypass, 1 },
                                                            "Bypass", false));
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

//==============================================================================
// Undo: each knob grab / button press becomes its own undo step.
void PluginProcessorBase::audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int)
{
    if (juce::MessageManager::existsAndIsCurrentThread())
        undoManager.beginNewTransaction();
}

//==============================================================================
void PluginProcessorBase::applyValues (const std::vector<std::pair<juce::String, float>>& values)
{
    undoManager.beginNewTransaction();

    for (auto* p : getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (ranged == nullptr || ranged->getParameterID() == CommonParamID::bypass)
            continue;

        auto normalised = ranged->getDefaultValue();
        for (const auto& [id, value] : values)
            if (id == ranged->getParameterID())
                normalised = ranged->convertTo0to1 (value);

        ranged->setValueNotifyingHost (normalised);
    }
}

juce::String PluginProcessorBase::getFactoryPresetName (int index) const
{
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : juce::String();
}

void PluginProcessorBase::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    applyValues (presets[(size_t) index].values);
    apvts.state.setProperty (presetProperty, index, nullptr);
    apvts.state.setProperty (presetNameProperty, presets[(size_t) index].name, nullptr);
}

int PluginProcessorBase::getCurrentPresetIndex() const
{
    return (int) apvts.state.getProperty (presetProperty, -1);
}

juce::String PluginProcessorBase::getCurrentPresetName() const
{
    const auto name = apvts.state.getProperty (presetNameProperty).toString();
    if (name.isNotEmpty())
        return name;
    const auto index = getCurrentPresetIndex();
    return index >= 0 ? getFactoryPresetName (index) : juce::String ("Init");
}

//==============================================================================
juce::File PluginProcessorBase::getUserPresetFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile (JucePlugin_Manufacturer)
               .getChildFile ("Presets")
               .getChildFile (juce::String (JucePlugin_Name).trim());
}

juce::Array<juce::File> PluginProcessorBase::getUserPresets() const
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*" + juce::String (userPresetExtension));
    files.sort();
    return files;
}

bool PluginProcessorBase::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty())
        return false;

    auto folder = getUserPresetFolder();
    if (! folder.createDirectory())
        return false;

    auto state = apvts.copyState();
    state.setProperty (presetProperty, -1, nullptr);
    state.setProperty (presetNameProperty, name, nullptr);
    state.removeProperty (uiScaleProperty, nullptr);

    const auto xml = state.createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (name + userPresetExtension)))
        return false;

    apvts.state.setProperty (presetProperty, -1, nullptr);
    apvts.state.setProperty (presetNameProperty, name, nullptr);
    return true;
}

bool PluginProcessorBase::loadUserPreset (const juce::File& file)
{
    const auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    auto loaded = juce::ValueTree::fromXml (*xml);
    std::vector<std::pair<juce::String, float>> values;

    // Apply as parameter changes (undoable, host-notified) rather than swapping the tree
    for (const auto& child : loaded)
        if (child.hasProperty ("id") && child.hasProperty ("value"))
            if (auto* param = apvts.getParameter (child["id"].toString()))
                if (param->getParameterID() != CommonParamID::bypass)
                    values.emplace_back (param->getParameterID(), (float) child["value"]);

    applyValues (values);
    apvts.state.setProperty (presetProperty, -1, nullptr);
    apvts.state.setProperty (presetNameProperty, file.getFileNameWithoutExtension(), nullptr);
    return true;
}

float PluginProcessorBase::getUiScale() const
{
    return juce::jlimit (0.6f, 1.8f, (float) apvts.state.getProperty (uiScaleProperty, 1.0f));
}

void PluginProcessorBase::setUiScale (float scale)
{
    apvts.state.setProperty (uiScaleProperty, scale, nullptr);
}

int PluginProcessorBase::getNumPrograms()                     { return juce::jmax (1, getNumFactoryPresets()); }
int PluginProcessorBase::getCurrentProgram()                  { return juce::jmax (0, getCurrentPresetIndex()); }
void PluginProcessorBase::setCurrentProgram (int index)        { loadFactoryPreset (index); }
const juce::String PluginProcessorBase::getProgramName (int i) { return getFactoryPresetName (i); }

//==============================================================================
void PluginProcessorBase::switchToSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == activeSlot)
        return;

    slots[(size_t) activeSlot] = apvts.copyState();

    if (slots[(size_t) slot].isValid())
    {
        undoManager.beginNewTransaction();
        apvts.replaceState (slots[(size_t) slot]);
    }

    activeSlot = slot;
}

void PluginProcessorBase::copyActiveSlotToOther()
{
    slots[(size_t) (1 - activeSlot)] = apvts.copyState();
}

//==============================================================================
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
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            undoManager.clearUndoHistory();
        }
}

juce::AudioProcessorParameter* PluginProcessorBase::getBypassParameter() const
{
    return apvts.getParameter (CommonParamID::bypass);
}

} // namespace kc
