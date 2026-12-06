#pragma once

#include "GainProcessor.h"

class GainEditor final : public kc::PluginEditorBase
{
public:
    explicit GainEditor (GainProcessor&);

private:
    void layoutContent (juce::Rectangle<int> area) override;

    kc::VUMeter inMeter, outMeter;
    kc::Knob gainKnob, panKnob;
    kc::Switch invertL, invertR, mono, bypass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainEditor)
};
