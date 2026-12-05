# Notes for Claude

- Owner builds on **Windows** (Visual Studio + CMake) and tests in **Reaper** and **FL Studio**. Only VST3 (+ Standalone) is built.
- Claude can't compile here; the owner builds and reports errors. Write code carefully against the JUCE version pinned in the root `CMakeLists.txt`.
- Brand name is a placeholder ("Koolcrane"); keep it in `KC_COMPANY_NAME` only, never hard-code it.
- Shared code goes in `modules/kc_core` (namespace `kc`). Plugins stay thin.
- Every plugin derives from `kc::PluginProcessorBase`, uses APVTS, and smooths every parameter that touches audio.
- No allocations, locks or logging on the audio thread.
- Planned order: Gain → EQ → Compressor → Saturation → Delay → Reverb → specialty (transient shaper, lo-fi, ducker, amp sim, swell).
