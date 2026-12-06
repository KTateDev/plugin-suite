#pragma once

#include "CompProcessor.h"

/** Transfer curve with a live input dot, plus a glowing gain-reduction bar. */
class CompScope final : public kc::Scope,
                        private juce::Timer
{
public:
    explicit CompScope (CompProcessor&);
    ~CompScope() override;

private:
    void paintGlass (juce::Graphics&, juce::Rectangle<float> glass) override;
    void timerCallback() override;

    CompProcessor& processor;
    float grDisplay = 0.0f, levelDisplay = -100.0f;
};

class CompEditor final : public kc::PluginEditorBase
{
public:
    explicit CompEditor (CompProcessor&);

private:
    void layoutContent (juce::Rectangle<int> area) override;

    CompScope scope;
    kc::ChoiceTabs modeTabs;
    kc::Knob threshold, ratio, attack, release, knee, makeup, mix, scFreq;
    kc::Switch scOn, autoGain, bypass;
    kc::VUMeter inMeter, outMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompEditor)
};
