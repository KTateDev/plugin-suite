#include "CompProcessor.h"
#include "CompEditor.h"

using namespace CompID;

namespace
{
    std::vector<kc::FactoryPreset> compPresets()
    {
        return {
            { "Init", {} },
            { "Drum Bus Glue",    { { mode, 1 }, { threshold, -16 }, { ratio, 2 },   { attack, 30 }, { release, 120 }, { knee, 6 },  { scOn, 1 }, { scFreq, 90 }, { autoGain, 1 } } },
            { "Vocal Leveler",    { { mode, 3 }, { threshold, -22 }, { ratio, 3 },   { attack, 12 }, { release, 250 }, { knee, 10 }, { autoGain, 1 } } },
            { "Punchy Kick",      { { mode, 2 }, { threshold, -14 }, { ratio, 4 },   { attack, 25 }, { release, 70 },  { knee, 4 } } },
            { "Snare Smack",      { { mode, 2 }, { threshold, -18 }, { ratio, 6 },   { attack, 8 },  { release, 90 },  { knee, 3 } } },
            { "Parallel Crush",   { { mode, 0 }, { threshold, -35 }, { ratio, 12 },  { attack, 1 },  { release, 80 },  { knee, 2 }, { mix, 35 }, { makeup, 10 } } },
            { "Bass Smoother",    { { mode, 3 }, { threshold, -20 }, { ratio, 4 },   { attack, 20 }, { release, 300 }, { knee, 8 }, { autoGain, 1 } } },
            { "Mix Bus Kiss",     { { mode, 1 }, { threshold, -10 }, { ratio, 1.5f },{ attack, 30 }, { release, 300 }, { knee, 9 }, { scOn, 1 }, { scFreq, 60 } } },
            { "Funk Guitar Snap", { { mode, 2 }, { threshold, -20 }, { ratio, 5 },   { attack, 3 },  { release, 60 },  { knee, 4 }, { autoGain, 1 } } },
        };
    }
}

CompProcessor::CompProcessor()
    : kc::PluginProcessorBase (createParameterLayout(), compPresets())
{
    const char* ids[] = { mode, threshold, ratio, attack, release, knee, makeup, mix, scFreq, scOn, autoGain };
    for (int i = 0; i < 11; ++i)
        p[i] = apvts.getRawParameterValue (ids[i]);
}

kc::PluginProcessorBase::ParameterLayout CompProcessor::createParameterLayout()
{
    using namespace kc::Params;
    ParameterLayout layout;

    auto ratioRange = juce::NormalisableRange<float> (1.0f, 20.0f, 0.01f);
    ratioRange.setSkewForCentre (4.0f);

    layout.add (choiceParam (mode, "Mode", Comp::modeNames, 0));
    layout.add (floatParam (threshold, "Threshold", { -60.0f, 0.0f, 0.1f }, -18.0f, db));
    layout.add (floatParam (CompID::ratio, "Ratio", ratioRange, 4.0f, kc::Params::ratio));
    layout.add (floatParam (attack, "Attack", logRange (0.1f, 100.0f), 10.0f, ms));
    layout.add (floatParam (release, "Release", logRange (10.0f, 2000.0f), 150.0f, ms));
    layout.add (floatParam (knee, "Knee", { 0.0f, 18.0f, 0.1f }, 6.0f, db));
    layout.add (floatParam (makeup, "Makeup", { -12.0f, 24.0f, 0.1f }, 0.0f, db));
    layout.add (floatParam (mix, "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, percent));
    layout.add (floatParam (scFreq, "Sidechain HPF", logRange (20.0f, 500.0f), 80.0f, hz, hzFromText));
    layout.add (boolParam (scOn, "Sidechain Filter", false));
    layout.add (boolParam (autoGain, "Auto Gain", false));
    return layout;
}

void CompProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& f : scFilter) f.reset();
    lastScFreq = -1.0f;
    envDb = 0.0f;
    rmsState = 0.0f;
    makeupGain.reset (sr, 0.05);
    mixAmount.reset (sr, 0.05);
    makeupGain.setCurrentAndTargetValue (1.0f);
    mixAmount.setCurrentAndTargetValue (p[pMix]->load() / 100.0f);
    inputMeter.reset();
    outputMeter.reset();
}

void CompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto n = buffer.getNumSamples();
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    inputMeter.push (buffer);

    if (isBypassed())
    {
        outputMeter.push (buffer);
        return;
    }

    const auto numChannels = juce::jmin (2, buffer.getNumChannels());
    const auto m = (Comp::Mode) juce::roundToInt (p[pMode]->load());
    const auto thresh = p[pThresh]->load();
    const auto ratioV = p[pRatio]->load();
    auto kneeV = p[pKnee]->load();
    auto attackMs = p[pAttack]->load();
    auto releaseMs = p[pRelease]->load();
    const bool useSc = p[pScOn]->load() > 0.5f;

    // Mode character
    float rmsMs = 0.0f;
    switch (m)
    {
        case Comp::Mode::glue:  rmsMs = 5.0f;  break;
        case Comp::Mode::opto:  rmsMs = 12.0f; attackMs = juce::jmax (attackMs, 8.0f); kneeV = juce::jmax (kneeV, 9.0f); break;
        case Comp::Mode::punch: attackMs *= 1.4f; break;   // lets more transient through
        case Comp::Mode::clean:
        default: break;
    }

    auto coeff = [this] (float msTime) { return std::exp (-1.0f / (juce::jmax (0.01f, msTime) * 0.001f * (float) sampleRate)); };
    const auto atk = coeff (attackMs);
    const auto rmsCoeff = rmsMs > 0.0f ? coeff (rmsMs) : 0.0f;

    if (useSc && std::abs (p[pScFreq]->load() - lastScFreq) > 0.01f)
    {
        lastScFreq = p[pScFreq]->load();
        const auto c = kc::BiquadCoeffs::fromArray (juce::dsp::IIR::ArrayCoefficients<double>::makeHighPass (sampleRate, (double) lastScFreq, 0.707));
        for (auto& f : scFilter) f.c = c;
    }

    auto makeupDb = p[pMakeup]->load();
    if (p[pAuto]->load() > 0.5f)
        makeupDb += Comp::autoMakeup (thresh, ratioV);
    makeupGain.setTargetValue (juce::Decibels::decibelsToGain (makeupDb));
    mixAmount.setTargetValue (p[pMix]->load() / 100.0f);

    float blockGr = 0.0f, blockLevel = -100.0f;

    auto* left  = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        const auto l = left[i];
        const auto r = right != nullptr ? right[i] : l;

        // Detector
        auto dl = l, dr = r;
        if (useSc)
        {
            dl = scFilter[0].process (dl);
            dr = scFilter[1].process (dr);
        }
        auto level = juce::jmax (std::abs (dl), std::abs (dr));
        if (rmsCoeff > 0.0f)
        {
            rmsState = level * level + rmsCoeff * (rmsState - level * level);
            level = std::sqrt (rmsState);
        }
        const auto levelDb = juce::Decibels::gainToDecibels (level, -100.0f);
        blockLevel = juce::jmax (blockLevel, levelDb);

        // Gain computer + ballistics (in dB)
        const auto target = Comp::gainReduction (levelDb, thresh, ratioV, kneeV);
        auto rel = releaseMs;
        if (m == Comp::Mode::opto)
            rel *= 1.0f + 2.0f * juce::jlimit (0.0f, 1.0f, -envDb / 12.0f);   // slower recovery after heavy GR
        else if (m == Comp::Mode::glue)
            rel *= target < envDb - 3.0f ? 0.7f : 1.0f;                       // a touch of program dependence
        const auto c = target < envDb ? atk : coeff (rel);
        envDb = target + c * (envDb - target);
        blockGr = juce::jmin (blockGr, envDb);

        const auto wetGain = juce::Decibels::decibelsToGain (envDb) * makeupGain.getNextValue();
        const auto wet = mixAmount.getNextValue();

        auto process = [&] (float x)
        {
            auto y = x * wetGain;
            if (m == Comp::Mode::punch)
                y = std::tanh (y * 1.15f) / 1.15f;   // gentle bite on peaks
            return x + (y - x) * wet;
        };

        left[i] = process (l);
        if (right != nullptr)
            right[i] = process (r);
    }

    // Publish meters (keep the deepest/loudest until the UI reads them)
    auto prevGr = grMeter.load();
    while (blockGr < prevGr && ! grMeter.compare_exchange_weak (prevGr, blockGr)) {}
    auto prevLevel = levelMeter.load();
    while (blockLevel > prevLevel && ! levelMeter.compare_exchange_weak (prevLevel, blockLevel)) {}

    outputMeter.push (buffer);
}

juce::AudioProcessorEditor* CompProcessor::createEditor()
{
    return new CompEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CompProcessor();
}
