# Koolcrane Plugin Suite

Mixing and production plugins (VST3) for hip-hop, jazz, funk and alt rock, built with [JUCE](https://juce.com).
Vintage luxury Bauhaus look: cream faceplate, glowing glass displays, brass trim, bakelite knobs, VU meters.

## Plugins

| Plugin | What it does |
|--------|--------------|
| **KC Gain** | Gain, balance, per-side polarity flip, mono check |
| **KC EQ** | 6-band EQ: low cut, 4 bell/shelf bands, high cut. Live analyzer, drag the nodes on the display |
| **KC Comp** | Bus compressor with Clean / Glue / Punch / Opto modes, sidechain HPF, auto gain, parallel mix |
| **KC Juice** | Saturation with Tape / Tube / Transformer / Fuzz modes, tone tilt, 4x oversampling |

Every plugin has factory presets, A/B compare, undo/redo, input/output VU meters, and a resizable window
(drag the bottom-right corner).

### Tips

- **Double-click** a knob to reset it.
- **EQ:** drag a node to move it; scroll the mouse wheel to change Q (or slope on the cuts); double-click a node to switch the band on/off.
- **A/B:** dial in a sound, click B, try something else, flip back. `A > B` copies the current setting to the other slot.

## Getting the plugins

### Option 1: download (no compiling)

Every push to `main` builds the plugins on GitHub. Go to the repo's **Actions** tab, open the latest
**Build plugins** run, and download **Koolcrane-Plugins-Windows** at the bottom. Tagged versions (`v0.2.0` etc.)
also appear under **Releases**.

### Option 2: build it yourself (Windows)

Needs Visual Studio 2022 or newer with "Desktop development with C++", CMake 3.25+, and Git.

```powershell
cmake --preset default          # first run downloads JUCE, takes a few minutes
cmake --build --preset release
```

Output goes to `build\plugins\<Name>\<Target>_artefacts\Release\` with `VST3\` and `Standalone\` folders inside.

### Installing

Copy the `.vst3` folders into `C:\Program Files\Common Files\VST3\`, then rescan in your DAW
(Reaper: Options > Preferences > Plug-ins > VST > Re-scan. FL Studio: Plugin Manager > Find plugins).

## Layout

```
CMakeLists.txt          Suite-wide settings (brand name, formats, JUCE version)
cmake/KcPlugin.cmake    kc_add_plugin() helper, one call per plugin
assets/fonts/           Jost + Space Mono (SIL Open Font License)
modules/kc_core/        Shared code
  dsp/                  Biquad, one-pole, spectrum analyzer, level metering
  processor/            Processor base (state, presets, A/B, undo), parameter helpers
  ui/                   Theme, editor base (chassis, nameplate, header), knob, switch,
                        VU meter, scope, tabs, preset bar, crane logo
plugins/<Name>/         One folder per plugin
.github/workflows/      Windows CI build + pluginval validation
```

## Adding a plugin

Fastest way:

```powershell
python tools/new_plugin.py Delay Kdl1 "Tape Delay"
```

That scaffolds `plugins/Delay/` (processor, editor with a scope, meters, mix/output, bypass), registers it with
CMake and the smoke tests, and adds a colour stub to `kc::Theme`. Then write the DSP and pick a colour.

By hand:

1. Create `plugins/<Name>/` with a `CMakeLists.txt` calling `kc_add_plugin(...)` with a unique 4-char `PLUGIN_CODE`.
2. Derive the processor from `kc::PluginProcessorBase`, passing a parameter layout and factory presets.
3. Derive the editor from `kc::PluginEditorBase`, add controls with `addToFace()`, and position them in `layoutContent()`.
   Build it from `kc::Knob`, `kc::Switch`, `kc::ChoiceTabs`, `kc::VUMeter`, and a `kc::Scope` subclass for the display.
4. Add a palette to `kc::Theme` and `add_subdirectory(<Name>)` to `plugins/CMakeLists.txt`.

## The crane logo

The crane is traced from `assets/crane/crane_source.jpg` into vector layers (outline, cream, body, crest/leg,
glasses) so every plugin can recolour it. If you update the artwork, keep it flat-colour on white with the
same palette and run:

```powershell
pip install numpy opencv-python scipy
python tools/trace_crane.py assets/crane/crane_source.jpg
```

## Licensing note

JUCE is dual-licensed: AGPLv3 (your code must be open source under the AGPL too) or the commercial
[JUCE 9 licence](https://juce.com/legal/juce-9-licence/). Personal use and an open repo are fine under the AGPL.
If you ever sell or distribute these plugins closed-source, read the JUCE 9 licence first: you may need a
commercial JUCE licence. The bundled fonts (Jost, Space Mono) are SIL OFL and fine to ship in plugins.
