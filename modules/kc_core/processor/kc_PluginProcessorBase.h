#pragma once

namespace kc
{

namespace CommonParamID
{
    inline constexpr const char* bypass = "bypass";
}

/** A factory preset: parameter values by ID (real units, not 0-1).
    Parameters not listed are reset to their defaults. */
struct FactoryPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

/** Base class for every plugin in the suite.

    Handles: stereo/mono layouts, parameter state, save/restore, host bypass,
    undo/redo, A/B comparison, factory presets, and input/output metering. */
class PluginProcessorBase : public juce::AudioProcessor,
                            private juce::AudioProcessorListener
{
public:
    using ParameterLayout = juce::AudioProcessorValueTreeState::ParameterLayout;

    PluginProcessorBase (ParameterLayout layout, std::vector<FactoryPreset> factoryPresets = {});
    ~PluginProcessorBase() override;

    //==========================================================================
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
    juce::UndoManager& getUndoManager() noexcept             { return undoManager; }
    LevelMeterSource& getInputMeter() noexcept              { return inputMeter; }
    LevelMeterSource& getOutputMeter() noexcept             { return outputMeter; }

    bool isBypassed() const noexcept { return bypassValue->load (std::memory_order_relaxed) > 0.5f; }

    // Presets (message thread) --------------------------------------------------
    int getNumFactoryPresets() const noexcept { return (int) presets.size(); }
    juce::String getFactoryPresetName (int index) const;
    void loadFactoryPreset (int index);
    int getCurrentPresetIndex() const;
    juce::String getCurrentPresetName() const;

    // User presets (message thread): saved as XML in Documents/<Company>/Presets/<Plugin>/
    static constexpr const char* userPresetExtension = ".kcpreset";
    juce::File getUserPresetFolder() const;
    juce::Array<juce::File> getUserPresets() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File&);

    // Window size, stored with the session
    float getUiScale() const;
    void setUiScale (float);

    // A/B comparison (message thread) ------------------------------------------
    int getActiveSlot() const noexcept { return activeSlot; }
    void switchToSlot (int slot);
    void copyActiveSlotToOther();

protected:
    juce::UndoManager undoManager;            // must be declared before apvts
    juce::AudioProcessorValueTreeState apvts;
    LevelMeterSource inputMeter, outputMeter;

private:
    static ParameterLayout addCommonParameters (ParameterLayout layout);
    void applyValues (const std::vector<std::pair<juce::String, float>>& values);

    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const juce::AudioProcessorListener::ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int) override;

    std::atomic<float>* bypassValue = nullptr;
    std::vector<FactoryPreset> presets;

    int activeSlot = 0;
    std::array<juce::ValueTree, 2> slots;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessorBase)
};

} // namespace kc
