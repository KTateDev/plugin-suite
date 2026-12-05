#pragma once

namespace kc
{

namespace CommonParamID
{
    inline constexpr const char* bypass = "bypass";
}

/** Base class for every plugin in the suite.

    Handles: stereo/mono bus layout, parameter state (APVTS), preset
    save/restore, a host-visible bypass parameter, and input/output meters.

    A plugin passes its own parameter layout into the constructor; the
    common parameters (bypass) are appended automatically. */
class PluginProcessorBase : public juce::AudioProcessor
{
public:
    using ParameterLayout = juce::AudioProcessorValueTreeState::ParameterLayout;

    explicit PluginProcessorBase (ParameterLayout layout);
    ~PluginProcessorBase() override = default;

    //==========================================================================
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }
    LevelMeterSource& getInputMeter() noexcept              { return inputMeter; }
    LevelMeterSource& getOutputMeter() noexcept             { return outputMeter; }

    bool isBypassed() const noexcept { return bypassValue->load (std::memory_order_relaxed) > 0.5f; }

protected:
    juce::AudioProcessorValueTreeState apvts;
    LevelMeterSource inputMeter, outputMeter;

private:
    static ParameterLayout addCommonParameters (ParameterLayout layout);

    std::atomic<float>* bypassValue = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessorBase)
};

} // namespace kc
