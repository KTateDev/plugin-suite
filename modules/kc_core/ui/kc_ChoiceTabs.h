#pragma once

namespace kc
{

/** A row of tabs. The active tab is an ink block with a Bauhaus quarter-round corner.
    Bind to a choice parameter, or use it free-standing with onChange. */
class ChoiceTabs : public juce::Component
{
public:
    explicit ChoiceTabs (juce::StringArray items = {});

    void setItems (const juce::StringArray&);
    void bind (juce::RangedAudioParameter&, juce::UndoManager* = nullptr);
    void unbind();

    int getSelected() const noexcept { return selected; }
    void setSelected (int index, juce::NotificationType = juce::sendNotification);

    std::function<void (int)> onChange;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    int indexAt (juce::Point<float>) const;

    juce::StringArray items;
    int selected = 0, hovered = -1;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoiceTabs)
};

} // namespace kc
