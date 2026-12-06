#pragma once

namespace kc
{

/** Base editor for every plugin. Draws the chassis, raised faceplate, sidebar,
    crane, nameplate and preset bar; the plugin lays out its own controls in the
    content area. Everything is laid out in fixed design pixels and scaled as a
    whole when the window is resized, so it stays crisp at any size. */
class PluginEditorBase : public juce::AudioProcessorEditor
{
public:
    struct Style
    {
        juce::String name;      // shown on the nameplate, e.g. "COMP"
        juce::String subtitle;  // e.g. "BUS COMPRESSOR"
        Palette palette;
    };

    static constexpr int designWidth = 980, designHeight = 640;

    PluginEditorBase (PluginProcessorBase&, Style);
    ~PluginEditorBase() override;

    void paint (juce::Graphics&) override;
    void resized() override;

protected:
    /** Call at the end of the subclass constructor, after adding components. */
    void finishSetup();

    /** Adds a control to the faceplate (positions are in design pixels). */
    void addToFace (juce::Component&);

    /** The area available for the plugin's own controls, in design pixels. */
    static juce::Rectangle<int> getContentArea();

    /** Position the plugin's controls inside `area` (design pixels). */
    virtual void layoutContent (juce::Rectangle<int> area) = 0;

    /** The faint Bauhaus composition printed on the faceplate behind the controls.
        Override for a custom one. */
    virtual void paintFaceArt (juce::Graphics&, juce::Rectangle<float> content);

    LookAndFeel lnf;   // declared first so it outlives every component
    Style style;
    PluginProcessorBase& processorBase;

private:
    struct Face : public juce::Component
    {
        explicit Face (PluginEditorBase& o) : owner (o) {}
        void paint (juce::Graphics& g) override { owner.paintFace (g); }
        PluginEditorBase& owner;
    };

    void paintFace (juce::Graphics&);
    void paintChassis (juce::Graphics&);
    void paintSidebar (juce::Graphics&, juce::Rectangle<float> face);
    void paintNameplate (juce::Graphics&, juce::Rectangle<float> plate);

    Face face { *this };
    CraneLogo crane;
    PresetBar presetBar;
    bool setupDone = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditorBase)
};

} // namespace kc
