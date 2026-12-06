#pragma once

#include <kc_core/kc_core.h>

namespace CompID
{
    inline constexpr const char* mode      = "mode";
    inline constexpr const char* threshold = "threshold";
    inline constexpr const char* ratio     = "ratio";
    inline constexpr const char* attack    = "attack";
    inline constexpr const char* release   = "release";
    inline constexpr const char* knee      = "knee";
    inline constexpr const char* makeup    = "makeup";
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* scFreq    = "scFreq";
    inline constexpr const char* scOn      = "scOn";
    inline constexpr const char* autoGain  = "autoGain";
}

namespace Comp
{
    enum class Mode { clean = 0, glue, punch, opto };
    inline const juce::StringArray modeNames { "CLEAN", "GLUE", "PUNCH", "OPTO" };

    /** Static gain computer: gain change in dB for an input level in dB (soft knee). */
    inline float gainReduction (float inDb, float threshold, float ratio, float knee)
    {
        const auto over = inDb - threshold;
        const auto slope = 1.0f / ratio - 1.0f;

        if (knee > 0.0f && std::abs (over) <= knee * 0.5f)
            return slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);

        return over > 0.0f ? slope * over : 0.0f;
    }

    inline float autoMakeup (float threshold, float ratio)
    {
        return -threshold * (1.0f - 1.0f / ratio) * 0.5f;
    }
}

class CompProcessor final : public kc::PluginProcessorBase
{
public:
    CompProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    /** UI: deepest gain reduction (dB, <= 0) and loudest detector level since last read. */
    float consumeGainReduction() noexcept  { return grMeter.exchange (0.0f); }
    float consumeDetectorLevel() noexcept  { return levelMeter.exchange (-100.0f); }

private:
    static ParameterLayout createParameterLayout();

    std::atomic<float>* p[11] {};
    enum { pMode, pThresh, pRatio, pAttack, pRelease, pKnee, pMakeup, pMix, pScFreq, pScOn, pAuto };

    double sampleRate = 44100.0;
    std::array<kc::Biquad, 2> scFilter;
    float lastScFreq = -1.0f;
    float envDb = 0.0f;         // smoothed gain reduction
    float rmsState = 0.0f;
    juce::SmoothedValue<float> makeupGain, mixAmount;

    std::atomic<float> grMeter { 0.0f }, levelMeter { -100.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompProcessor)
};
