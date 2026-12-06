#pragma once

#include "JuiceProcessor.h"

/** The saturation curve for the current mode and drive, with a live level dot. */
class JuiceScope final : public kc::Scope,
                         private juce::Timer
{
public:
    explicit JuiceScope (JuiceProcessor&);
    ~JuiceScope() override;

private:
    void paintGlass (juce::Graphics&, juce::Rectangle<float> glass) override;
    void timerCallback() override;

    JuiceProcessor& processor;
    float level = 0.0f;
};

class JuiceEditor final : public kc::PluginEditorBase
{
public:
    explicit JuiceEditor (JuiceProcessor&);

private:
    void layoutContent (juce::Rectangle<int> area) override;

    JuiceScope scope;
    kc::ChoiceTabs modeTabs;
    kc::Knob drive, tone, mix, output;
    kc::Switch autoGain, bypass;
    kc::VUMeter inMeter, outMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JuiceEditor)
};
