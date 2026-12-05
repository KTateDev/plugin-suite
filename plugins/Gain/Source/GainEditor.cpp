#include "GainEditor.h"

GainEditor::GainEditor (GainProcessor& p)
    : juce::AudioProcessorEditor (p),
      gainProcessor (p),
      gainKnob (p.getState(), GainParamID::gain, "Gain", true),
      panKnob  (p.getState(), GainParamID::pan,  "Balance", true),
      invertLAttachment (p.getState(), GainParamID::invertL,          invertLButton),
      invertRAttachment (p.getState(), GainParamID::invertR,          invertRButton),
      monoAttachment    (p.getState(), GainParamID::mono,             monoButton),
      bypassAttachment  (p.getState(), kc::CommonParamID::bypass,     bypassButton),
      inputMeter  (p.getInputMeter(),  "IN"),
      outputMeter (p.getOutputMeter(), "OUT")
{
    setLookAndFeel (&lnf);

    for (auto* c : std::initializer_list<juce::Component*> { &header, &gainKnob, &panKnob,
                                                             &invertLButton, &invertRButton, &monoButton, &bypassButton,
                                                             &inputMeter, &outputMeter })
        addAndMakeVisible (c);

    setSize (440, 300);
}

GainEditor::~GainEditor()
{
    setLookAndFeel (nullptr);
}

void GainEditor::paint (juce::Graphics& g)
{
    g.fillAll (kc::Theme::background);
}

void GainEditor::resized()
{
    auto area = getLocalBounds();

    header.setBounds (area.removeFromTop (40));
    area.reduce (16, 14);

    inputMeter.setBounds  (area.removeFromLeft (28));
    outputMeter.setBounds (area.removeFromRight (28));
    area.reduce (16, 0);

    auto buttonRow = area.removeFromBottom (30);
    area.removeFromBottom (12);

    const auto knobWidth = area.getWidth() / 2;
    gainKnob.setBounds (area.removeFromLeft (knobWidth).reduced (6));
    panKnob.setBounds  (area.reduced (6));

    const auto buttonWidth = buttonRow.getWidth() / 4;
    for (auto* b : { &invertLButton, &invertRButton, &monoButton, &bypassButton })
        b->setBounds (buttonRow.removeFromLeft (buttonWidth).reduced (3, 0));
}
