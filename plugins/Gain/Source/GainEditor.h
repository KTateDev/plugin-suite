#pragma once

#include "GainProcessor.h"

class GainEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GainEditor (GainProcessor&);
    ~GainEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    GainProcessor& gainProcessor;

    // Must be declared before the components that use it.
    kc::LookAndFeel lnf { kc::Theme::amber };

    kc::Header header { "Gain" };

    kc::Knob gainKnob;
    kc::Knob panKnob;

    juce::ToggleButton invertLButton { "Phase L" };
    juce::ToggleButton invertRButton { "Phase R" };
    juce::ToggleButton monoButton    { "Mono" };
    juce::ToggleButton bypassButton  { "Bypass" };

    ButtonAttachment invertLAttachment;
    ButtonAttachment invertRAttachment;
    ButtonAttachment monoAttachment;
    ButtonAttachment bypassAttachment;

    kc::LevelMeter inputMeter;
    kc::LevelMeter outputMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainEditor)
};
