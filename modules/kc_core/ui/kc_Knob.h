#pragma once

namespace kc
{

/** Engraved label above, bakelite knob, lit glass readout below.
    Can be re-pointed at another parameter (used by the EQ's band tabs). */
class Knob : public juce::Component
{
public:
    using Size = LookAndFeel::KnobSize;

    Knob (juce::AudioProcessorValueTreeState&, const juce::String& parameterID,
          const juce::String& caption, Size = Size::normal, bool bipolar = false);

    void bind (const juce::String& parameterID, const juce::String& caption, bool bipolar = false);

    void paint (juce::Graphics&) override;
    void resized() override;
    void enablementChanged() override { repaint(); }
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    juce::Slider& getSlider() noexcept { return slider; }

    /** Preferred size for a given knob size (design pixels). */
    static juce::Point<int> preferredSize (Size);

private:
    juce::AudioProcessorValueTreeState& state;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String caption;
    Size size;

    juce::Rectangle<float> labelArea, wellArea;
    juce::TextEditor entry;   // click the readout to type a value

    void showEntry();
    void commitEntry();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

} // namespace kc
