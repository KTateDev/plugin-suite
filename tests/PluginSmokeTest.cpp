// Headless smoke test for one plugin. Linked against the plugin's shared code,
// it creates the processor through createPluginFilter() and checks that:
//  - audio stays finite and bounded across sample rates and block sizes
//  - random parameter automation never produces NaN/inf or runaway levels
//  - every factory preset loads and processes cleanly
//  - state save/restore round-trips every parameter
//  - A/B switching and undo don't break anything
//  - bypass passes audio through unchanged (apart from latency)

#include <juce_audio_processors/juce_audio_processors.h>
#include <kc_core/kc_core.h>
#include <iostream>

// createPluginFilter() is declared by juce_audio_processors.h and defined by the plugin.

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        if (! ok)
        {
            ++failures;
            std::cerr << "  FAIL: " << what << std::endl;
        }
    }

    void fillTestSignal (juce::AudioBuffer<float>& b, juce::Random& rng, double sr, double& phase)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto s = 0.5f * (float) std::sin (phase) + 0.15f * (rng.nextFloat() * 2.0f - 1.0f);
            phase += juce::MathConstants<double>::twoPi * 110.0 / sr;
            for (int ch = 0; ch < b.getNumChannels(); ++ch)
                b.setSample (ch, i, s * (ch == 0 ? 1.0f : 0.9f));
        }
    }

    struct BlockStats { bool finite = true; float peak = 0.0f; };

    BlockStats stats (const juce::AudioBuffer<float>& b)
    {
        BlockStats s;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const auto v = b.getSample (ch, i);
                if (! std::isfinite (v)) s.finite = false;
                s.peak = juce::jmax (s.peak, std::abs (v));
            }
        return s;
    }

    /** Runs audio through the processor. Returns the peak output, flags non-finite output. */
    float run (juce::AudioProcessor& p, double sr, int blockSize, int numBlocks, juce::Random& rng,
               bool automate, const juce::String& context)
    {
        p.setRateAndBufferSizeDetails (sr, blockSize);
        p.prepareToPlay (sr, blockSize);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        double phase = 0.0;
        float peak = 0.0f;
        auto params = p.getParameters();

        for (int blk = 0; blk < numBlocks; ++blk)
        {
            if (automate && blk % 4 == 0)
                for (auto* param : params)
                    if (param != p.getBypassParameter() && rng.nextFloat() < 0.3f)
                        param->setValueNotifyingHost (rng.nextFloat());

            // Vary block size within the prepared maximum, like real hosts do
            const auto n = automate ? juce::jmax (1, blockSize - rng.nextInt (blockSize / 2 + 1)) : blockSize;
            buffer.setSize (2, n, false, false, true);
            fillTestSignal (buffer, rng, sr, phase);
            p.processBlock (buffer, midi);

            const auto s = stats (buffer);
            if (! s.finite)
            {
                check (false, context + ": non-finite output at block " + juce::String (blk));
                break;
            }
            peak = juce::jmax (peak, s.peak);
        }

        p.releaseResources();
        return peak;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // message manager for parameter listeners
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    auto& p = *processor;
    auto* kc = dynamic_cast<kc::PluginProcessorBase*> (&p);

    std::cout << "Testing " << p.getName() << std::endl;
    check (kc != nullptr, "processor derives from kc::PluginProcessorBase");

    p.enableAllBuses();
    juce::Random rng (1234);

    // 1. Default settings across rates and block sizes
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int bs : { 32, 256, 1024 })
        {
            const auto ctx = "default @" + juce::String (sr) + "/" + juce::String (bs);
            const auto peak = run (p, sr, bs, 60, rng, false, ctx);
            check (peak > 0.001f, ctx + ": output is silent");
            check (peak < 8.0f, ctx + ": output peak too high (" + juce::String (peak) + ")");
        }

    // 2. Random automation
    {
        const auto peak = run (p, 48000.0, 512, 400, rng, true, "automation");
        check (peak < 64.0f, "automation: runaway level (" + juce::String (peak) + ")");
    }

    if (kc != nullptr)
    {
        // 3. Every factory preset
        for (int i = 0; i < kc->getNumFactoryPresets(); ++i)
        {
            kc->loadFactoryPreset (i);
            check (kc->getCurrentPresetIndex() == i, "preset index after loading " + kc->getFactoryPresetName (i));
            const auto peak = run (p, 44100.0, 256, 40, rng, false, "preset " + kc->getFactoryPresetName (i));
            check (peak < 8.0f, "preset " + kc->getFactoryPresetName (i) + ": peak too high (" + juce::String (peak) + ")");
        }

        // 4. A/B and undo shouldn't throw or corrupt state
        kc->switchToSlot (1);
        kc->switchToSlot (0);
        kc->copyActiveSlotToOther();
        kc->getUndoManager().undo();
        kc->getUndoManager().redo();
    }

    // 5. State round trip
    {
        auto params = p.getParameters();
        for (auto* param : params)
            if (param != p.getBypassParameter())
                param->setValueNotifyingHost (rng.nextFloat());

        // Compare as text so switches/choices (which snap to steps) compare by what the user sees
        std::vector<juce::String> before;
        for (auto* param : params) before.push_back (param->getCurrentValueAsText());

        juce::MemoryBlock state;
        p.getStateInformation (state);

        for (auto* param : params)
            if (param != p.getBypassParameter())
                param->setValueNotifyingHost (rng.nextFloat());

        p.setStateInformation (state.getData(), (int) state.getSize());

        for (size_t i = 0; i < params.size(); ++i)
            check (params[(int) i]->getCurrentValueAsText() == before[i],
                   "state round trip for " + params[(int) i]->getName (64) + " (" + before[i]
                       + " -> " + params[(int) i]->getCurrentValueAsText() + ")");
    }

    // 6. Bypass passes audio through (after latency)
    if (auto* bypass = p.getBypassParameter())
    {
        bypass->setValueNotifyingHost (1.0f);
        p.setRateAndBufferSizeDetails (48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        const auto latency = p.getLatencySamples();

        juce::AudioBuffer<float> in (2, 512), buffer (2, 512);
        juce::MidiBuffer midi;
        double phase = 0.0;
        float maxError = 0.0f;
        std::vector<float> history;
        for (int blk = 0; blk < 8; ++blk)
        {
            fillTestSignal (in, rng, 48000.0, phase);
            buffer.makeCopyOf (in);
            for (int i = 0; i < 512; ++i) history.push_back (in.getSample (0, i));
            p.processBlock (buffer, midi);
            if (blk >= 2)
                for (int i = 0; i < 512; ++i)
                {
                    const auto idx = (size_t) (blk * 512 + i - latency);
                    if (idx >= history.size()) continue;
                    maxError = juce::jmax (maxError, std::abs (buffer.getSample (0, i) - history[idx]));
                }
        }
        check (maxError < 1.0e-4f, "bypass is transparent (max error " + juce::String (maxError) + ")");
        p.releaseResources();
    }

    if (failures == 0)
        std::cout << "  All checks passed" << std::endl;
    else
        std::cout << "  " << failures << " check(s) failed" << std::endl;

    return failures == 0 ? 0 : 1;
}
