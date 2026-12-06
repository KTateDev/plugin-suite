#include "EqProcessor.h"
#include "EqEditor.h"

namespace
{
    // Default band positions: low cut, low, low-mid, high-mid, high, high cut
    constexpr float defaultFreq[Eq::numBands] = { 30.0f, 100.0f, 500.0f, 2500.0f, 9000.0f, 18000.0f };
    constexpr int defaultType[Eq::numBands]   = { 0, (int) Eq::Type::lowShelf, 0, 0, (int) Eq::Type::highShelf, 0 };

    std::vector<kc::FactoryPreset> eqPresets()
    {
        using Eq::id;
        return {
            { "Init", {} },
            { "Vocal Presence",   { { id (0, "on"), 1 }, { id (0, "freq"), 90 },  { id (2, "freq"), 300 }, { id (2, "gain"), -2.5f }, { id (2, "q"), 1.2f },
                                    { id (3, "freq"), 3200 }, { id (3, "gain"), 2.5f }, { id (3, "q"), 0.9f }, { id (4, "gain"), 2.0f }, { id (4, "freq"), 11000 } } },
            { "Kick Knock",       { { id (1, "freq"), 60 }, { id (1, "gain"), 3.0f }, { id (2, "freq"), 350 }, { id (2, "gain"), -4.0f }, { id (2, "q"), 1.4f },
                                    { id (3, "freq"), 3500 }, { id (3, "gain"), 3.0f }, { id (3, "q"), 1.6f } } },
            { "Snare Crack",      { { id (0, "on"), 1 }, { id (0, "freq"), 70 }, { id (2, "freq"), 200 }, { id (2, "gain"), 2.0f },
                                    { id (3, "freq"), 900 }, { id (3, "gain"), -2.5f }, { id (4, "freq"), 6000 }, { id (4, "gain"), 3.0f } } },
            { "Warm Low End",     { { id (1, "freq"), 110 }, { id (1, "gain"), 2.5f }, { id (2, "freq"), 250 }, { id (2, "gain"), -1.5f }, { id (4, "gain"), -1.5f } } },
            { "Dusty Sample",     { { id (0, "on"), 1 }, { id (0, "freq"), 120 }, { id (0, "slope"), 2 }, { id (5, "on"), 1 }, { id (5, "freq"), 7500 },
                                    { id (2, "freq"), 900 }, { id (2, "gain"), 3.0f }, { id (2, "q"), 0.6f } } },
            { "Funk Guitar Bite", { { id (0, "on"), 1 }, { id (0, "freq"), 110 }, { id (2, "freq"), 400 }, { id (2, "gain"), -2.0f },
                                    { id (3, "freq"), 2200 }, { id (3, "gain"), 3.0f }, { id (3, "q"), 1.1f } } },
            { "Air Lift",         { { id (4, "freq"), 12000 }, { id (4, "gain"), 3.5f }, { id (4, "q"), 0.6f } } },
            { "Bass Clarity",     { { id (0, "on"), 1 }, { id (0, "freq"), 35 }, { id (2, "freq"), 250 }, { id (2, "gain"), -3.0f },
                                    { id (3, "freq"), 900 }, { id (3, "gain"), 2.5f } } },
        };
    }
}

EqProcessor::EqProcessor()
    : kc::PluginProcessorBase (createParameterLayout(), eqPresets())
{
    for (int b = 0; b < Eq::numBands; ++b)
    {
        auto& p = params[(size_t) b];
        p.on   = apvts.getRawParameterValue (Eq::id (b, "on"));
        p.freq = apvts.getRawParameterValue (Eq::id (b, "freq"));
        if (Eq::isCut (b))
            p.slope = apvts.getRawParameterValue (Eq::id (b, "slope"));
        else
        {
            p.gain = apvts.getRawParameterValue (Eq::id (b, "gain"));
            p.q    = apvts.getRawParameterValue (Eq::id (b, "q"));
            p.type = apvts.getRawParameterValue (Eq::id (b, "type"));
        }
    }
    outputParam = apvts.getRawParameterValue (outputID);
}

kc::PluginProcessorBase::ParameterLayout EqProcessor::createParameterLayout()
{
    using namespace kc::Params;
    ParameterLayout layout;

    for (int b = 0; b < Eq::numBands; ++b)
    {
        const auto name = Eq::isCut (b) ? (b == 0 ? juce::String ("Low Cut") : juce::String ("High Cut"))
                                        : "Band " + juce::String (b);

        layout.add (boolParam (Eq::id (b, "on"), name + " On", ! Eq::isCut (b)));
        layout.add (floatParam (Eq::id (b, "freq"), name + " Freq", logRange (20.0f, 20000.0f),
                                defaultFreq[b], hz, hzFromText));

        if (Eq::isCut (b))
        {
            layout.add (choiceParam (Eq::id (b, "slope"), name + " Slope", Eq::slopeNames, 1));
        }
        else
        {
            layout.add (floatParam (Eq::id (b, "gain"), name + " Gain", { -18.0f, 18.0f, 0.01f }, 0.0f, db));
            layout.add (floatParam (Eq::id (b, "q"), name + " Q", logRange (0.1f, 10.0f), 0.8f,
                                    [] (float v, int) { return juce::String (v, 2); }));
            layout.add (choiceParam (Eq::id (b, "type"), name + " Type", Eq::typeNames, defaultType[b]));
        }
    }

    layout.add (floatParam (outputID, "Output", { -12.0f, 12.0f, 0.01f }, 0.0f, db));
    return layout;
}

Eq::BandSettings EqProcessor::getBandSettings (int band) const
{
    const auto& p = params[(size_t) band];
    Eq::BandSettings s;
    s.on    = p.on->load() > 0.5f;
    s.freq  = p.freq->load();
    s.gainDb = p.gain != nullptr ? p.gain->load() : 0.0f;
    s.q     = p.q != nullptr ? p.q->load() : 0.707f;
    s.type  = p.type != nullptr ? juce::roundToInt (p.type->load()) : 0;
    s.slope = p.slope != nullptr ? juce::roundToInt (p.slope->load()) : 1;
    return s;
}

void EqProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    analyzer.prepare (sr);
    outputGain.reset (sr, 0.03);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    for (int b = 0; b < Eq::numBands; ++b)
    {
        auto& state = bands[(size_t) b];
        state.current = getBandSettings (b);
        if (! Eq::isCut (b) && ! state.current.on)
            state.current.gainDb = 0.0f;
        for (auto& ch : state.filters)
            for (auto& f : ch)
                f.reset();
        updateBand (b, 1.0f);
    }

    inputMeter.reset();
    outputMeter.reset();
}

void EqProcessor::updateBand (int band, float k)
{
    auto& state = bands[(size_t) band];
    auto target = getBandSettings (band);

    // A switched-off bell/shelf glides to 0 dB instead of clicking out.
    if (! Eq::isCut (band) && ! target.on)
        target.gainDb = 0.0f;

    auto& c = state.current;
    const auto prevStages = state.numStages;
    c.on = target.on;
    c.type = target.type;
    c.slope = target.slope;
    c.freq   = std::exp (std::log (c.freq) + (std::log (target.freq) - std::log (c.freq)) * k);
    c.gainDb = c.gainDb + (target.gainDb - c.gainDb) * k;
    c.q      = std::exp (std::log (c.q) + (std::log (target.q) - std::log (c.q)) * k);

    state.numStages = Eq::design (band, c, sampleRate, state.coeffs);

    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < Eq::maxStages; ++s)
        {
            auto& f = state.filters[(size_t) ch][(size_t) s];
            f.c = state.coeffs[(size_t) s];
            if (s >= prevStages && s < state.numStages)
                f.reset();
        }
}

void EqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    inputMeter.push (buffer);

    if (isBypassed())
    {
        outputMeter.push (buffer);
        analyzer.push (buffer);
        return;
    }

    const auto numChannels = juce::jmin (2, buffer.getNumChannels());
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    // Coefficients are re-designed every 32 samples, gliding toward the targets.
    constexpr int subBlock = 32;
    const auto k = (float) (1.0 - std::exp (-(double) subBlock / (0.02 * sampleRate)));

    for (int start = 0; start < numSamples; start += subBlock)
    {
        const auto n = juce::jmin (subBlock, numSamples - start);

        for (int b = 0; b < Eq::numBands; ++b)
        {
            updateBand (b, k);
            auto& state = bands[(size_t) b];
            const bool active = Eq::isCut (b) ? state.current.on : std::abs (state.current.gainDb) > 0.001f;
            if (! active)
                continue;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch, start);
                for (int s = 0; s < state.numStages; ++s)
                {
                    auto& f = state.filters[(size_t) ch][(size_t) s];
                    for (int i = 0; i < n; ++i)
                        data[i] = f.process (data[i]);
                }
            }
        }
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const auto gain = outputGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[i] *= gain;
    }

    outputMeter.push (buffer);
    analyzer.push (buffer);
}

juce::AudioProcessorEditor* EqProcessor::createEditor()
{
    return new EqEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EqProcessor();
}
