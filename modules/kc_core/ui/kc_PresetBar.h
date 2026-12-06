#pragma once

namespace kc
{

/** Preset well (click for the list, arrows to step), A/B compare with copy,
    and undo/redo. Lives in the header of every plugin. */
class PresetBar : public juce::Component,
                  private juce::Timer
{
public:
    explicit PresetBar (PluginProcessorBase&);
    ~PresetBar() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    enum class Hit { none, well, prev, next, slotA, slotB, copy, undo, redo };

    void timerCallback() override;
    Hit hitAt (juce::Point<float>) const;
    void step (int delta);
    void showMenu();
    void drawPlate (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool active, bool enabled, Hit);
    void showSaveField();
    void hideSaveField();

    juce::TextEditor nameField;

    PluginProcessorBase& processor;
    juce::Rectangle<float> wellArea, prevArea, nextArea, slotAArea, slotBArea, copyArea, undoArea, redoArea;
    Hit hovered = Hit::none;

    juce::String lastName;
    int lastSlot = -1;
    bool lastCanUndo = false, lastCanRedo = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};

} // namespace kc
