#pragma once

#include "EqBands.h"

class EqProcessor final : public kc::PluginProcessorBase
{
public:
    EqProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    /** Current target settings for a band (message thread: for drawing). */
    Eq::BandSettings getBandSettings (int band) const;

    kc::SpectrumAnalyzer& getAnalyzer() noexcept { return analyzer; }

    static constexpr const char* outputID = "output";

private:
    static ParameterLayout createParameterLayout();

    struct BandParams
    {
        std::atomic<float>* on = nullptr;
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* slope = nullptr;
    };

    struct BandState
    {
        Eq::BandSettings current;     // smoothed values used for the filter
        int numStages = 0;
        std::array<kc::BiquadCoeffs, Eq::maxStages> coeffs;
        std::array<std::array<kc::Biquad, Eq::maxStages>, 2> filters;   // [channel][stage]
    };

    void updateBand (int band, float smoothing);

    std::array<BandParams, Eq::numBands> params;
    std::array<BandState, Eq::numBands> bands;
    std::atomic<float>* outputParam = nullptr;
    juce::SmoothedValue<float> outputGain;
    kc::SpectrumAnalyzer analyzer;
    double sampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EqProcessor)
};
