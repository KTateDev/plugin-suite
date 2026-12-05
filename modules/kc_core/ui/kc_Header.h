#pragma once

namespace kc
{

/** Title bar shared by every plugin: brand on the left, plugin name on the right.
    The crane logo will slot in on the left once the artwork is ready. */
class Header : public juce::Component
{
public:
    explicit Header (const juce::String& pluginName);

    void paint (juce::Graphics&) override;

private:
    juce::String pluginName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Header)
};

} // namespace kc
