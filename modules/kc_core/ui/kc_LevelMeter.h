#pragma once

namespace kc
{

/** Vertical stereo peak meter reading from a LevelMeterSource. */
class LevelMeter : public juce::Component,
                   private juce::Timer
{
public:
    LevelMeter (LevelMeterSource& source, const juce::String& caption);
    ~LevelMeter() override;

    void paint (juce::Graphics&) override;

    static constexpr float minDb = -60.0f;
    static constexpr float maxDb = 6.0f;

private:
    void timerCallback() override;

    LevelMeterSource& source;
    juce::String caption;
    std::array<float, LevelMeterSource::maxChannels> levelDb {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
};

} // namespace kc
