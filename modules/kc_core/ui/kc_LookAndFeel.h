#pragma once

namespace kc
{

/** Shared look for the suite. Holds the plugin's palette so any component can
    ask for it with kc::paletteOf(component). */
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (Palette);

    const Palette& getPalette() const noexcept { return palette; }

    enum class KnobSize { small, normal, big };

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}

private:
    Palette palette;
    juce::SharedResourcePointer<FontSet> fonts;          // keeps fonts alive while the UI exists
    juce::SharedResourcePointer<Paint::GrainTile> grain; // same for the grain texture
};

/** The palette of the kc::LookAndFeel in use by a component (or a default). */
Palette paletteOf (const juce::Component&);

} // namespace kc
