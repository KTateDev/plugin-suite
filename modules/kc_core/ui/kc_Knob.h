#pragma once

namespace kc
{

/** Rotary knob + caption, wired to a parameter. Double-click resets to default. */
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state,
          const juce::String& parameterID,
          const juce::String& caption,
          bool bipolar = false);

    void resized() override;

    juce::Slider& getSlider() noexcept { return slider; }

private:
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label  label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

} // namespace kc
