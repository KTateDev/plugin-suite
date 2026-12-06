#include "GainProcessor.h"
#include "GainEditor.h"

static std::vector<kc::FactoryPreset> gainPresets()
{
    using namespace GainParamID;
    return {
        { "Init",            {} },
        { "Boost +6",        { { gain, 6.0f } } },
        { "Pad -6",          { { gain, -6.0f } } },
        { "Pad -12",         { { gain, -12.0f } } },
        { "Mono Check",      { { mono, 1.0f } } },
        { "Flip Polarity",   { { invertL, 1.0f }, { invertR, 1.0f } } },
        { "Lean Left",       { { pan, -25.0f } } },
        { "Lean Right",      { { pan, 25.0f } } },
    };
}

GainProcessor::GainProcessor()
    : kc::PluginProcessorBase (createParameterLayout(), gainPresets())
{
    gainParam    = apvts.getRawParameterValue (GainParamID::gain);
    panParam     = apvts.getRawParameterValue (GainParamID::pan);
    invertLParam = apvts.getRawParameterValue (GainParamID::invertL);
    invertRParam = apvts.getRawParameterValue (GainParamID::invertR);
    monoParam    = apvts.getRawParameterValue (GainParamID::mono);
}

kc::PluginProcessorBase::ParameterLayout GainProcessor::createParameterLayout()
{
    ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { GainParamID::gain, 1 }, "Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { GainParamID::pan, 1 }, "Balance",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
            {
                const auto amount = juce::roundToInt (std::abs (v));
                if (amount == 0) return juce::String ("C");
                return (v < 0.0f ? "L " : "R ") + juce::String (amount);
            })
            .withValueFromStringFunction ([] (const juce::String& text)
            {
                const auto t = text.trim().toUpperCase();
                if (t.startsWith ("L")) return -t.substring (1).trim().getFloatValue();
                if (t.startsWith ("R")) return  t.substring (1).trim().getFloatValue();
                if (t == "C")           return 0.0f;
                return t.getFloatValue();
            })));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { GainParamID::invertL, 1 }, "Invert Left",  false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { GainParamID::invertR, 1 }, "Invert Right", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { GainParamID::mono,    1 }, "Mono",         false));

    return layout;
}

std::pair<float, float> GainProcessor::computeChannelGains (int numChannels) const
{
    const auto level = juce::Decibels::decibelsToGain (gainParam->load());

    // Balance (not pan law): turning right only turns the left side down, and vice versa.
    const auto pan  = numChannels > 1 ? panParam->load() / 100.0f : 0.0f;
    const auto balL = pan > 0.0f ? 1.0f - pan : 1.0f;
    const auto balR = pan < 0.0f ? 1.0f + pan : 1.0f;

    const auto polL = invertLParam->load() > 0.5f ? -1.0f : 1.0f;
    const auto polR = invertRParam->load() > 0.5f ? -1.0f : 1.0f;

    return { level * balL * polL, level * balR * polR };
}

void GainProcessor::prepareToPlay (double sampleRate, int)
{
    constexpr double rampSeconds = 0.02;

    const auto [gL, gR] = computeChannelGains (getTotalNumOutputChannels());

    smoothedGainL.reset (sampleRate, rampSeconds);
    smoothedGainR.reset (sampleRate, rampSeconds);
    smoothedGainL.setCurrentAndTargetValue (gL);
    smoothedGainR.setCurrentAndTargetValue (gR);

    inputMeter.reset();
    outputMeter.reset();
}

void GainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numIn      = getTotalNumInputChannels();
    const auto numOut     = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    for (auto ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    inputMeter.push (buffer);

    if (isBypassed())
    {
        outputMeter.push (buffer);
        return;
    }

    const auto numChannels = juce::jmin (numOut, buffer.getNumChannels());

    if (numChannels >= 2 && monoParam->load() > 0.5f)
    {
        auto* left  = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            const auto mid = 0.5f * (left[i] + right[i]);
            left[i]  = mid;
            right[i] = mid;
        }
    }

    const auto [gL, gR] = computeChannelGains (numChannels);
    smoothedGainL.setTargetValue (gL);
    smoothedGainR.setTargetValue (gR);

    if (numChannels >= 1)
    {
        auto* left = buffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
            left[i] *= smoothedGainL.getNextValue();
    }

    if (numChannels >= 2)
    {
        auto* right = buffer.getWritePointer (1);
        for (int i = 0; i < numSamples; ++i)
            right[i] *= smoothedGainR.getNextValue();
    }
    else
    {
        smoothedGainR.skip (numSamples);
    }

    outputMeter.push (buffer);
}

juce::AudioProcessorEditor* GainProcessor::createEditor()
{
    return new GainEditor (*this);
}

// Entry point JUCE calls to create the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GainProcessor();
}
