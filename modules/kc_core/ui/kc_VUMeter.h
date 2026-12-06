#pragma once

namespace kc
{

/** Needle VU meter with a warm backlight tinted by the plugin colour.
    Calibrated so 0 VU = -18 dBFS RMS. The small lamp flashes on peaks near 0 dBFS. */
class VUMeter : public juce::Component,
                private juce::Timer
{
public:
    VUMeter (LevelMeterSource&, const juce::String& label);
    ~VUMeter() override;

    void paint (juce::Graphics&) override;

    static constexpr float referenceDbfs = -18.0f;

private:
    void timerCallback() override;

    LevelMeterSource& source;
    juce::String label;
    float vu = -20.0f;     // needle position in VU
    int peakHoldFrames = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VUMeter)
};

} // namespace kc
