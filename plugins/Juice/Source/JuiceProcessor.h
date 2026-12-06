#pragma once

#include <kc_core/kc_core.h>

namespace JuiceID
{
    inline constexpr const char* mode     = "mode";
    inline constexpr const char* drive    = "drive";
    inline constexpr const char* tone     = "tone";
    inline constexpr const char* mix      = "mix";
    inline constexpr const char* output   = "output";
    inline constexpr const char* autoGain = "autoGain";
}

namespace Juice
{
    enum class Mode { tape = 0, tube, transformer, fuzz };
    inline const juce::StringArray modeNames { "TAPE", "TUBE", "XFMR", "FUZZ" };

    /** The static waveshaper for each mode (input already scaled by drive). */
    inline float shape (Mode m, float x)
    {
        switch (m)
        {
            case Mode::tube:
            {
                // Biased, asymmetric curve: adds even harmonics
                constexpr float bias = 0.22f;
                return (std::tanh (x + bias) - std::tanh (bias)) * 1.05f;
            }
            case Mode::transformer:
            {
                // Soft cubic clip with a rounder knee
                const auto y = x * 0.8f;
                if (y > 1.0f)  return 0.6667f;
                if (y < -1.0f) return -0.6667f;
                return y - y * y * y / 3.0f;
            }
            case Mode::fuzz:
                return 0.65f * std::atan (x * 4.0f);
            case Mode::tape:
            default:
                return std::tanh (x);
        }
    }

    /** Rough loudness compensation so turning up drive doesn't just get louder. */
    inline float autoGainDb (float driveDb) { return -driveDb * 0.55f; }
}

class JuiceProcessor final : public kc::PluginProcessorBase
{
public:
    JuiceProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    float consumeDriveLevel() noexcept { return driveLevel.exchange (0.0f); }

private:
    static ParameterLayout createParameterLayout();

    std::atomic<float>* p[6] {};
    enum { pMode, pDrive, pTone, pMix, pOutput, pAuto };

    static constexpr int osFactorLog2 = 2;   // 4x oversampling
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dryBuffer;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 4096 };

    std::array<kc::OnePole, 2> xfmrLow, tapeRolloff, toneSplit, dcBlock;
    juce::SmoothedValue<float> driveGain, outGain, mixAmount, toneAmount;
    double sampleRate = 44100.0;

    std::atomic<float> driveLevel { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuiceProcessor)
};
