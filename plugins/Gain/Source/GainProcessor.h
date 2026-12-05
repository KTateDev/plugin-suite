#pragma once

#include <kc_core/kc_core.h>

namespace GainParamID
{
    inline constexpr const char* gain    = "gain";
    inline constexpr const char* pan     = "pan";
    inline constexpr const char* invertL = "invertL";
    inline constexpr const char* invertR = "invertR";
    inline constexpr const char* mono    = "mono";
}

/** Utility: gain, balance, polarity flip per side, mono sum. */
class GainProcessor final : public kc::PluginProcessorBase
{
public:
    GainProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

private:
    static ParameterLayout createParameterLayout();

    /** Target gain for each channel: level * balance * polarity. */
    std::pair<float, float> computeChannelGains (int numChannels) const;

    std::atomic<float>* gainParam    = nullptr;
    std::atomic<float>* panParam     = nullptr;
    std::atomic<float>* invertLParam = nullptr;
    std::atomic<float>* invertRParam = nullptr;
    std::atomic<float>* monoParam    = nullptr;

    juce::SmoothedValue<float> smoothedGainL, smoothedGainR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainProcessor)
};
