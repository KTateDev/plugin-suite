#pragma once

namespace kc::Theme
{
    // Base palette shared by every plugin. Each plugin can pick its own accent.
    inline const juce::Colour background  { 0xff17181b };
    inline const juce::Colour panel       { 0xff1f2024 };
    inline const juce::Colour outline     { 0xff2c2e33 };
    inline const juce::Colour knobTrack   { 0xff34363c };
    inline const juce::Colour knobBody    { 0xff26282d };
    inline const juce::Colour text        { 0xffe8e4dc };
    inline const juce::Colour textDim     { 0xff8d8a84 };

    // Accents (one per plugin keeps the suite consistent but recognisable)
    inline const juce::Colour amber       { 0xffe8a33d };
    inline const juce::Colour teal        { 0xff3fb8af };
    inline const juce::Colour coral       { 0xffe0674f };
    inline const juce::Colour violet      { 0xff9a7fe0 };

    // Meter
    inline const juce::Colour meterLow    { 0xff5fbf6f };
    inline const juce::Colour meterMid    { 0xffe8c23d };
    inline const juce::Colour meterHigh   { 0xffe0503d };

    inline constexpr float cornerRadius = 6.0f;
}
