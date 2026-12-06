#pragma once

namespace kc::Params
{
    /** Logarithmic range, e.g. for frequency and time. */
    inline juce::NormalisableRange<float> logRange (float min, float max)
    {
        return { min, max,
                 [] (float start, float end, float t) { return start * std::pow (end / start, t); },
                 [] (float start, float end, float v) { return std::log (v / start) / std::log (end / start); },
                 [] (float start, float end, float v) { return juce::jlimit (start, end, v); } };
    }

    inline juce::String hz (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : juce::String (juce::roundToInt (v)) + " Hz";
    }

    inline float hzFromText (const juce::String& t)
    {
        const auto s = t.trim().toLowerCase();
        const auto v = s.getFloatValue();
        return s.containsChar ('k') ? v * 1000.0f : v;
    }

    inline juce::String db (float v, int)       { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; }
    inline juce::String ms (float v, int)       { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; }
    inline juce::String percent (float v, int)  { return juce::String (juce::roundToInt (v)) + " %"; }
    inline juce::String ratio (float v, int)    { return (v >= 19.95f ? juce::String ("inf") : juce::String (v, v < 10.0f ? 1 : 0)) + " : 1"; }

    inline std::unique_ptr<juce::AudioParameterFloat> floatParam (const juce::String& id, const juce::String& name,
                                                                  juce::NormalisableRange<float> range, float def,
                                                                  std::function<juce::String (float, int)> toText,
                                                                  std::function<float (const juce::String&)> fromText = nullptr)
    {
        auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (toText));
        if (fromText)
            attrs = attrs.withValueFromStringFunction (std::move (fromText));
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
    }

    inline std::unique_ptr<juce::AudioParameterBool> boolParam (const juce::String& id, const juce::String& name, bool def)
    {
        return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
    }

    inline std::unique_ptr<juce::AudioParameterChoice> choiceParam (const juce::String& id, const juce::String& name,
                                                                    const juce::StringArray& choices, int def)
    {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, def);
    }
}
