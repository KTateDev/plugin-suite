# Notes for Claude

- Owner builds on **Windows** and tests in **Reaper** and **FL Studio**. Only VST3 (+ Standalone) is shipped.
- CI (`.github/workflows/build.yml`) builds every push on Windows and runs pluginval. Check it after pushing.
- You can compile-check locally on Linux against the pinned JUCE and render the standalone apps under Xvfb
  (`import -window root`) to look at the UI before pushing. Do that for any UI change.
- Brand name is a placeholder ("Koolcrane"); the company name lives in `KC_COMPANY_NAME`. Plugin display names are
  placeholders too (owner will rename later).
- Shared code goes in `modules/kc_core` (namespace `kc`). Plugins stay thin.
- Every plugin derives from `kc::PluginProcessorBase` / `kc::PluginEditorBase`, uses APVTS, and smooths every
  parameter that touches audio. No allocations, locks or logging on the audio thread.

## Design language (agreed with the owner)

Vintage luxury + Bauhaus, modern UX. Three materials:
- **Cream paper** faceplate with very subtle grain, raised in a dark brushed **chassis** with bevel and slotted brass screws.
- **Ink glass** wells for anything live (scope, readouts, preset name). The plugin's colour appears as *light* inside them (soft glow).
- **Brass** for hairlines, engraving, tags, screws.

Each plugin has its own muted accent (see `kc::Theme`) and the crane logo is recoloured with it. The nameplate is a
Bauhaus lozenge with brass-inlay letters under frosted glass. Owner dislikes: diagonal stripes, halftone dots,
heavy grain, plain offset rectangles, using shapes (circle/square/triangle) as per-plugin identity marks.

## Tools

- `tools/trace_crane.py assets/crane/crane_source.jpg` regenerates `kc_CraneArt.h` (vector crane, colour slots) from the owner's art. Re-run if the art changes.
- `tools/new_plugin.py <Name> <Code> "<Subtitle>"` scaffolds a plugin (verified to build and pass smoke tests).

## Roadmap

Done: Gain, EQ, Comp, Juice (saturation). Next: Delay, Reverb, then specialty (transient shaper, lo-fi, ducker,
amp sim, pre-drop swell). Done extras: traced crane from the owner's art, user presets, typed value entry, remembered window size. Ideas: oversampling choice, MIDI learn, resizable presets browser.
