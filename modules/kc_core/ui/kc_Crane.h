#pragma once

namespace kc
{

/** The Koolcrane mascot, traced from the original artwork (tools/trace_crane.py) so each plugin can recolour it.
    Body/eye take the palette accent; crest and leg take the secondary colour. */
class CraneLogo : public juce::Component
{
public:
    explicit CraneLogo (Palette);

    void paint (juce::Graphics&) override;

    /** Draws the crane scaled to fit an area. Usable without the component. */
    static void draw (juce::Graphics&, juce::Rectangle<float> area, Palette);

private:
    Palette palette;
};

} // namespace kc
