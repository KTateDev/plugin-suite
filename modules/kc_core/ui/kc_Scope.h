#pragma once

namespace kc
{

/** The glowing glass display in a rounded ink bezel with brass trim, corner
    screws, a glass sheen and an engraved tag. Subclasses draw the contents. */
class Scope : public juce::Component
{
public:
    explicit Scope (const juce::String& tag);

    void paint (juce::Graphics&) override;

    juce::Rectangle<float> getGlassArea() const;

protected:
    /** Draw inside the glass (already clipped). */
    virtual void paintGlass (juce::Graphics&, juce::Rectangle<float> glass) = 0;

    /** Faint grid lines at the given x and y positions (in glass coordinates). */
    static void drawGrid (juce::Graphics&, juce::Rectangle<float> glass,
                          const std::vector<float>& xs, const std::vector<float>& ys, float dashedY = -1.0f);

    /** Small axis label inside the glass. */
    static void axisLabel (juce::Graphics&, const juce::String&, juce::Point<float> position,
                           juce::Justification = juce::Justification::centred);

    juce::String tag;
};

} // namespace kc
