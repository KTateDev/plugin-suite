#pragma once

namespace kc
{

/** Bat-handle toggle switch with a jewel lamp above and an engraved label below.
    Bind it to a bool parameter, or leave it unbound and use onClick. */
class Switch : public juce::ToggleButton
{
public:
    explicit Switch (const juce::String& label);
    Switch (juce::AudioProcessorValueTreeState&, const juce::String& parameterID, const juce::String& label);

    void bind (juce::AudioProcessorValueTreeState&, const juce::String& parameterID);

    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

    static juce::Point<int> preferredSize() { return { 80, 92 }; }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Switch)
};

} // namespace kc
