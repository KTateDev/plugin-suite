#include "JuiceProcessor.h"
#include "JuiceEditor.h"

using namespace JuiceID;

namespace
{
    std::vector<kc::FactoryPreset> juicePresets()
    {
        return {
            { "Init", {} },
            { "Dusty Tape",      { { mode, 0 }, { drive, 9 },  { tone, -25 }, { mix, 100 } } },
            { "Warm Vocal",      { { mode, 1 }, { drive, 5 },  { tone, 10 },  { mix, 70 } } },
            { "808 Grit",        { { mode, 2 }, { drive, 14 }, { tone, -10 }, { mix, 60 } } },
            { "Bass Weight",     { { mode, 2 }, { drive, 8 },  { tone, -30 }, { mix, 100 } } },
            { "Drum Smash",      { { mode, 0 }, { drive, 18 }, { tone, 15 },  { mix, 45 } } },
            { "Tube Keys",       { { mode, 1 }, { drive, 10 }, { tone, -5 },  { mix, 100 } } },
            { "Fuzz Guitar",     { { mode, 3 }, { drive, 16 }, { tone, 20 },  { mix, 100 } } },
            { "Gentle Glue",     { { mode, 0 }, { drive, 3 },  { tone, 0 },   { mix, 100 } } },
        };
    }
}

JuiceProcessor::JuiceProcessor()
    : kc::PluginProcessorBase (createParameterLayout(), juicePresets())
{
    const char* ids[] = { mode, drive, tone, mix, output, autoGain };
    for (int i = 0; i < 6; ++i)
        p[i] = apvts.getRawParameterValue (ids[i]);
}

kc::PluginProcessorBase::ParameterLayout JuiceProcessor::createParameterLayout()
{
    using namespace kc::Params;
    ParameterLayout layout;
    layout.add (choiceParam (mode, "Mode", Juice::modeNames, 0));
    layout.add (floatParam (drive, "Drive", { 0.0f, 24.0f, 0.1f }, 6.0f, db));
    layout.add (floatParam (tone, "Tone", { -100.0f, 100.0f, 1.0f }, 0.0f,
                            [] (float v, int)
                            {
                                const auto a = juce::roundToInt (std::abs (v));
                                return a == 0 ? juce::String ("Flat") : (v < 0 ? "Dark " : "Bright ") + juce::String (a);
                            }));
    layout.add (floatParam (mix, "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, percent));
    layout.add (floatParam (output, "Output", { -24.0f, 12.0f, 0.1f }, 0.0f, db));
    layout.add (boolParam (autoGain, "Auto Gain", true));
    return layout;
}

void JuiceProcessor::prepareToPlay (double sr, int hostBlockSize)
{
    sampleRate = sr;
    // Headroom in case a host sends slightly bigger blocks than announced
    const auto samplesPerBlock = juce::jmax (512, hostBlockSize * 2);
    const auto channels = (size_t) juce::jmax (1, getTotalNumOutputChannels());

    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (channels, osFactorLog2,
                        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampler->initProcessing ((size_t) samplesPerBlock);
    const auto latency = juce::roundToInt (oversampler->getLatencyInSamples());
    setLatencySamples (latency);

    dryBuffer.setSize ((int) channels, samplesPerBlock);
    dryDelay.prepare ({ sr, (juce::uint32) samplesPerBlock, (juce::uint32) channels });
    dryDelay.setMaximumDelayInSamples (juce::jmax (8, latency + 8));
    dryDelay.setDelay ((float) latency);
    dryDelay.reset();

    const auto osRate = sr * (1 << osFactorLog2);
    for (int ch = 0; ch < 2; ++ch)
    {
        xfmrLow[(size_t) ch].setCutoff (180.0f, osRate);
        tapeRolloff[(size_t) ch].setCutoff (15000.0f, osRate);
        toneSplit[(size_t) ch].setCutoff (1200.0f, sr);
        dcBlock[(size_t) ch].setCutoff (8.0f, sr);
        xfmrLow[(size_t) ch].reset(); tapeRolloff[(size_t) ch].reset();
        toneSplit[(size_t) ch].reset(); dcBlock[(size_t) ch].reset();
    }

    for (auto* s : { &driveGain, &outGain, &mixAmount, &toneAmount })
        s->reset (sr, 0.04);
    driveGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p[pDrive]->load()));
    outGain.setCurrentAndTargetValue (1.0f);
    mixAmount.setCurrentAndTargetValue (p[pMix]->load() / 100.0f);
    toneAmount.setCurrentAndTargetValue (p[pTone]->load() / 100.0f);

    inputMeter.reset();
    outputMeter.reset();
}

void JuiceProcessor::releaseResources()
{
    if (oversampler != nullptr)
        oversampler->reset();
}

void JuiceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto n = buffer.getNumSamples();
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    inputMeter.push (buffer);

    const auto numChannels = juce::jmin (2, buffer.getNumChannels(), (int) oversampler->numChannels);
    if (n > dryBuffer.getNumSamples())
    {
        jassertfalse; // block larger than prepared; pass through rather than crash
        outputMeter.push (buffer);
        return;
    }

    // Keep a latency-matched dry copy (also used when bypassed so timing never jumps)
    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, juce::jmin (n, dryBuffer.getNumSamples()));
    {
        juce::dsp::AudioBlock<float> dryBlock (dryBuffer.getArrayOfWritePointers(), (size_t) numChannels, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (dryBlock);
        dryDelay.process (ctx);
    }

    if (isBypassed())
    {
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.copyFrom (ch, 0, dryBuffer, ch, 0, n);
        outputMeter.push (buffer);
        return;
    }

    const auto m = (Juice::Mode) juce::roundToInt (p[pMode]->load());
    const auto driveDb = p[pDrive]->load();
    driveGain.setTargetValue (juce::Decibels::decibelsToGain (driveDb));
    auto outDb = p[pOutput]->load();
    if (p[pAuto]->load() > 0.5f)
        outDb += Juice::autoGainDb (driveDb);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    mixAmount.setTargetValue (p[pMix]->load() / 100.0f);
    toneAmount.setTargetValue (p[pTone]->load() / 100.0f);

    // --- Saturate at 4x ---
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numChannels, (size_t) n);
    auto up = oversampler->processSamplesUp (block);
    const auto upN = (int) up.getNumSamples();
    const auto factor = upN / juce::jmax (1, n);

    float peak = 0.0f;
    for (int i = 0; i < upN; ++i)
    {
        const auto drv = (i % factor == 0) ? driveGain.getNextValue() : driveGain.getCurrentValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* d = up.getChannelPointer ((size_t) ch);
            auto x = d[i] * drv;
            peak = juce::jmax (peak, std::abs (x));

            if (m == Juice::Mode::transformer)
            {
                // Low end drives the core harder
                const auto low = xfmrLow[(size_t) ch].lowpass (x);
                x = x + low * 0.8f;
                d[i] = Juice::shape (m, x) * 0.8f;
            }
            else if (m == Juice::Mode::tape)
            {
                d[i] = tapeRolloff[(size_t) ch].lowpass (Juice::shape (m, x));
            }
            else
            {
                d[i] = Juice::shape (m, x);
            }
        }
    }
    oversampler->processSamplesDown (block);

    // --- Tone tilt, DC block, output and mix at the base rate ---
    for (int i = 0; i < n; ++i)
    {
        const auto tilt = toneAmount.getNextValue();
        const auto og = outGain.getNextValue();
        const auto wet = mixAmount.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            auto x = dcBlock[(size_t) ch].highpass (d[i]);

            // Tilt around 1.2 kHz: positive = brighter, negative = darker (about +/-6 dB at the extremes)
            const auto low = toneSplit[(size_t) ch].lowpass (x);
            const auto high = x - low;
            x = low * (1.0f - tilt * 0.5f) + high * (1.0f + tilt);

            const auto dry = dryBuffer.getSample (ch, i);
            d[i] = dry + (x * og - dry) * wet;
        }
    }

    auto prev = driveLevel.load();
    while (peak > prev && ! driveLevel.compare_exchange_weak (prev, peak)) {}

    outputMeter.push (buffer);
}

juce::AudioProcessorEditor* JuiceProcessor::createEditor()
{
    return new JuiceEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JuiceProcessor();
}
