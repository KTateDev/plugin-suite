# Koolcrane Plugin Suite

A suite of mixing and production plugins (VST3) for hip-hop, jazz, funk and alt rock, built with [JUCE](https://juce.com).

## Layout

```
CMakeLists.txt          Suite-wide settings (brand name, formats, JUCE version)
cmake/KcPlugin.cmake    kc_add_plugin() helper, one call per plugin
modules/kc_core/        Shared code: processor base, meters, look & feel, knobs
plugins/<Name>/         One folder per plugin
```

## Plugins

| Plugin  | Status  |
|---------|---------|
| KC Gain | v0.1: gain, balance, polarity flip L/R, mono, in/out meters |

## Build (Windows)

Needs Visual Studio 2022 or newer with "Desktop development with C++", CMake 3.25+, and Git.

```powershell
cmake --preset default          # first run downloads JUCE, takes a few minutes
cmake --build --preset release
```

Output:

- VST3: `build/plugins/Gain/KcGain_artefacts/Release/VST3/KC Gain.vst3`
- Standalone app: `build/plugins/Gain/KcGain_artefacts/Release/Standalone/KC Gain.exe`

To load it in Reaper or FL Studio, copy the `.vst3` folder into `C:\Program Files\Common Files\VST3\` and rescan plugins.
(Or configure with `-DKC_COPY_PLUGINS=ON` from an admin terminal to copy automatically after each build.)

## Adding a plugin

1. Create `plugins/<Name>/` with a `CMakeLists.txt` calling `kc_add_plugin(...)` with a unique 4-char `PLUGIN_CODE`.
2. Derive the processor from `kc::PluginProcessorBase` and pass it a parameter layout.
3. Build the editor from `kc::LookAndFeel`, `kc::Header`, `kc::Knob` and `kc::LevelMeter`.
4. Add `add_subdirectory(<Name>)` to `plugins/CMakeLists.txt`.
