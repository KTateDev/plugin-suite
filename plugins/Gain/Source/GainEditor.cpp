#include "GainEditor.h"

GainEditor::GainEditor (GainProcessor& p)
    : kc::PluginEditorBase (p, { "GAIN", "Utility Gain Stage", kc::Theme::gain }),
      inMeter  (p.getInputMeter(),  "Input"),
      outMeter (p.getOutputMeter(), "Output"),
      gainKnob (p.getState(), GainParamID::gain, "Gain",    kc::Knob::Size::big,    true),
      panKnob  (p.getState(), GainParamID::pan,  "Balance", kc::Knob::Size::normal, true),
      invertL  (p.getState(), GainParamID::invertL, "Phase L"),
      invertR  (p.getState(), GainParamID::invertR, "Phase R"),
      mono     (p.getState(), GainParamID::mono,    "Mono"),
      bypass   (p.getState(), kc::CommonParamID::bypass, "Bypass")
{
    for (auto* c : std::initializer_list<juce::Component*> { &inMeter, &outMeter, &gainKnob, &panKnob,
                                                             &invertL, &invertR, &mono, &bypass })
        addToFace (*c);

    finishSetup();
}

void GainEditor::layoutContent (juce::Rectangle<int> area)
{
    // Left: the two VU meters stacked, as the hero
    auto meters = area.removeFromLeft (340);
    const auto meterH = (meters.getHeight() - 24) / 2;
    inMeter.setBounds  (meters.removeFromTop (meterH));
    meters.removeFromTop (24);
    outMeter.setBounds (meters.removeFromTop (meterH));

    area.removeFromLeft (40);

    // Right: knobs on top, switches below
    auto switches = area.removeFromBottom (kc::Switch::preferredSize().y);
    const auto sw = switches.getWidth() / 4;
    for (auto* s : { &invertL, &invertR, &mono, &bypass })
        s->setBounds (switches.removeFromLeft (sw).withSizeKeepingCentre (kc::Switch::preferredSize().x, switches.getHeight()));

    area.removeFromBottom (16);
    const auto big = kc::Knob::preferredSize (kc::Knob::Size::big);
    const auto normal = kc::Knob::preferredSize (kc::Knob::Size::normal);
    auto left = area.removeFromLeft (area.getWidth() / 2);
    gainKnob.setBounds (left.withSizeKeepingCentre (big.x, big.y));
    panKnob.setBounds  (area.withSizeKeepingCentre (normal.x, normal.y));
}
