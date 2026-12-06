#!/usr/bin/env python3
"""Scaffold a new plugin in the suite.

    python tools/new_plugin.py Delay Kdl1 "Tape Delay"

Creates plugins/<Name>/ with a processor, an editor with a scope, CMake wiring,
registers it in plugins/CMakeLists.txt and tests/CMakeLists.txt, and adds a
palette stub to kc::Theme. Then build and start filling in the DSP.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)

    name = sys.argv[1]
    code = sys.argv[2]
    subtitle = sys.argv[3] if len(sys.argv) > 3 else name

    if not re.fullmatch(r"[A-Z][A-Za-z0-9]*", name):
        sys.exit("Name must be CamelCase letters/digits, e.g. Delay")
    if not re.fullmatch(r"[A-Za-z0-9]{4}", code) or not any(c.isupper() for c in code):
        sys.exit("Plugin code must be 4 characters with at least one uppercase letter, e.g. Kdl1")

    target = "Kc" + name
    folder = ROOT / "plugins" / name
    if folder.exists():
        sys.exit(f"{folder} already exists")

    lower = name[0].lower() + name[1:]
    files = {
        "CMakeLists.txt": f'''kc_add_plugin({target}
    PRODUCT_NAME "KC {name}"
    PLUGIN_CODE  {code}
    SOURCES
        Source/{name}Processor.cpp
        Source/{name}Editor.cpp
)
''',
        f"Source/{name}Processor.h": f'''#pragma once

#include <kc_core/kc_core.h>

namespace {name}ID
{{
    inline constexpr const char* mix    = "mix";
    inline constexpr const char* output = "output";
}}

class {name}Processor final : public kc::PluginProcessorBase
{{
public:
    {name}Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {{}}

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

private:
    static ParameterLayout createParameterLayout();

    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    juce::SmoothedValue<float> mixSmoothed, outSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR ({name}Processor)
}};
''',
        f"Source/{name}Processor.cpp": f'''#include "{name}Processor.h"
#include "{name}Editor.h"

using namespace {name}ID;

static std::vector<kc::FactoryPreset> {lower}Presets()
{{
    return {{
        {{ "Init", {{}} }},
    }};
}}

{name}Processor::{name}Processor()
    : kc::PluginProcessorBase (createParameterLayout(), {lower}Presets())
{{
    mixParam = apvts.getRawParameterValue ({name}ID::mix);
    outputParam = apvts.getRawParameterValue ({name}ID::output);
}}

kc::PluginProcessorBase::ParameterLayout {name}Processor::createParameterLayout()
{{
    using namespace kc::Params;
    ParameterLayout layout;
    layout.add (floatParam ({name}ID::mix, "Mix", {{ 0.0f, 100.0f, 0.1f }}, 100.0f, percent));
    layout.add (floatParam ({name}ID::output, "Output", {{ -24.0f, 12.0f, 0.1f }}, 0.0f, db));
    return layout;
}}

void {name}Processor::prepareToPlay (double sampleRate, int)
{{
    mixSmoothed.reset (sampleRate, 0.03);
    outSmoothed.reset (sampleRate, 0.03);
    mixSmoothed.setCurrentAndTargetValue (mixParam->load() / 100.0f);
    outSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    inputMeter.reset();
    outputMeter.reset();
}}

void {name}Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{{
    juce::ScopedNoDenormals noDenormals;
    const auto n = buffer.getNumSamples();
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    inputMeter.push (buffer);
    if (isBypassed())
    {{
        outputMeter.push (buffer);
        return;
    }}

    mixSmoothed.setTargetValue (mixParam->load() / 100.0f);
    outSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    const auto numChannels = juce::jmin (2, buffer.getNumChannels());
    for (int i = 0; i < n; ++i)
    {{
        const auto wet = mixSmoothed.getNextValue();
        const auto g = outSmoothed.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {{
            auto* d = buffer.getWritePointer (ch);
            const auto dry = d[i];
            const auto processed = dry;   // TODO: the effect goes here
            d[i] = (dry + (processed - dry) * wet) * g;
        }}
    }}

    outputMeter.push (buffer);
}}

juce::AudioProcessorEditor* {name}Processor::createEditor()
{{
    return new {name}Editor (*this);
}}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{{
    return new {name}Processor();
}}
''',
        f"Source/{name}Editor.h": f'''#pragma once

#include "{name}Processor.h"

class {name}Scope final : public kc::Scope,
                          private juce::Timer
{{
public:
    explicit {name}Scope ({name}Processor&);
    ~{name}Scope() override;

private:
    void paintGlass (juce::Graphics&, juce::Rectangle<float> glass) override;
    void timerCallback() override {{ repaint(); }}

    {name}Processor& processor;
}};

class {name}Editor final : public kc::PluginEditorBase
{{
public:
    explicit {name}Editor ({name}Processor&);

private:
    void layoutContent (juce::Rectangle<int> area) override;

    {name}Scope scope;
    kc::Knob mix, output;
    kc::Switch bypass;
    kc::VUMeter inMeter, outMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR ({name}Editor)
}};
''',
        f"Source/{name}Editor.cpp": f'''#include "{name}Editor.h"

using namespace kc;

{name}Scope::{name}Scope ({name}Processor& p) : Scope ("{name.upper()}"), processor (p)
{{
    startTimerHz (30);
}}

{name}Scope::~{name}Scope()
{{
    stopTimer();
}}

void {name}Scope::paintGlass (juce::Graphics& g, juce::Rectangle<float> glass)
{{
    const auto accent = paletteOf (*this).accent;
    drawGrid (g, glass, {{}}, {{}}, glass.getCentreY());

    // TODO: draw something meaningful for this effect
    juce::Path line;
    line.startNewSubPath (glass.getX(), glass.getCentreY());
    line.lineTo (glass.getRight(), glass.getCentreY());
    Paint::glowPath (g, line, accent);
}}

{name}Editor::{name}Editor ({name}Processor& p)
    : PluginEditorBase (p, {{ "{name.upper()}", "{subtitle}", Theme::{lower} }}),
      scope (p),
      mix    (p.getState(), {name}ID::mix,    "Mix"),
      output (p.getState(), {name}ID::output, "Output", Knob::Size::small, true),
      bypass (p.getState(), CommonParamID::bypass, "Bypass"),
      inMeter  (p.getInputMeter(),  "Input"),
      outMeter (p.getOutputMeter(), "Output")
{{
    for (auto* c : std::initializer_list<juce::Component*> {{ &scope, &mix, &output, &bypass, &inMeter, &outMeter }})
        addToFace (*c);

    finishSetup();
}}

void {name}Editor::layoutContent (juce::Rectangle<int> area)
{{
    auto right = area.removeFromRight (240);
    area.removeFromRight (20);

    scope.setBounds (area.removeFromTop (226));
    area.removeFromTop (40);
    const auto ks = Knob::preferredSize (Knob::Size::normal);
    mix.setBounds (area.removeFromTop (ks.y).removeFromLeft (ks.x + 10).withSizeKeepingCentre (ks.x, ks.y));

    inMeter.setBounds (right.removeFromTop (104));
    right.removeFromTop (10);
    outMeter.setBounds (right.removeFromTop (104));
    right.removeFromTop (12);
    const auto small = Knob::preferredSize (Knob::Size::small);
    output.setBounds (right.removeFromTop (small.y).withSizeKeepingCentre (small.x, small.y));
    right.removeFromTop (10);
    const auto sw = Switch::preferredSize();
    bypass.setBounds (right.removeFromTop (sw.y).withSizeKeepingCentre (sw.x, sw.y));
}}
''',
    }

    for rel, content in files.items():
        path = folder / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, newline="\n")

    # Register the plugin
    plugins_cmake = ROOT / "plugins" / "CMakeLists.txt"
    plugins_cmake.write_text(plugins_cmake.read_text() + f"add_subdirectory({name})\n", newline="\n")

    tests_cmake = ROOT / "tests" / "CMakeLists.txt"
    text = tests_cmake.read_text()
    text = re.sub(r"foreach\(plugin ([^)]*)\)", lambda m: f"foreach(plugin {m.group(1)} {target})", text, count=1)
    tests_cmake.write_text(text, newline="\n")

    theme = ROOT / "modules" / "kc_core" / "ui" / "kc_Theme.h"
    text = theme.read_text()
    marker = "    inline const Palette juice"
    line_end = text.index("\n", text.index(marker))
    stub = (f"\n    inline const Palette {lower:<5} {{ juce::Colour (0xff9a8fb8), juce::Colour (0xffc99a3f) }};"
            "  // TODO: pick a colour")
    theme.write_text(text[:line_end] + stub + text[line_end:], newline="\n")

    print(f"Created plugins/{name} ({target}, code {code}).")
    print(f"Next: pick its colour in kc_Theme.h, write the DSP in {name}Processor.cpp, and rebuild.")


if __name__ == "__main__":
    main()
