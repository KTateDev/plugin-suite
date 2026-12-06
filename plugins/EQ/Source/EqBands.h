#pragma once

#include <kc_core/kc_core.h>

/** Band layout and filter design shared by the DSP and the display. */
namespace Eq
{
    constexpr int numBands = 6;          // 0 = low cut, 1-4 = bells/shelves, 5 = high cut
    constexpr int maxStages = 4;         // 48 dB/oct cuts need 4 biquads

    enum class Type { bell = 0, lowShelf, highShelf };
    inline const juce::StringArray typeNames { "Bell", "Low Shelf", "High Shelf" };
    inline const juce::StringArray slopeNames { "12 dB/oct", "24 dB/oct", "48 dB/oct" };

    inline bool isCut (int band) { return band == 0 || band == numBands - 1; }

    inline juce::String id (int band, const char* what) { return "b" + juce::String (band) + "_" + what; }

    inline juce::String bandLabel (int band)
    {
        if (band == 0) return "LC";
        if (band == numBands - 1) return "HC";
        return juce::String (band);
    }

    /** Settings for one band in real units. */
    struct BandSettings
    {
        bool on = true;
        float freq = 1000.0f, gainDb = 0.0f, q = 0.8f;
        int type = 0, slope = 1;
    };

    /** Designs the filter stages for a band. Returns the number of stages used. */
    inline int design (int band, const BandSettings& s, double sr, std::array<kc::BiquadCoeffs, maxStages>& out)
    {
        using AC = juce::dsp::IIR::ArrayCoefficients<double>;
        const auto f = juce::jlimit (10.0, sr * 0.49, (double) s.freq);

        if (isCut (band))
        {
            static constexpr double q12[] = { 0.70710678 };
            static constexpr double q24[] = { 0.54119610, 1.30656296 };
            static constexpr double q48[] = { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };
            const double* qs = s.slope == 0 ? q12 : s.slope == 1 ? q24 : q48;
            const int n = s.slope == 0 ? 1 : s.slope == 1 ? 2 : 4;

            for (int i = 0; i < n; ++i)
                out[(size_t) i] = kc::BiquadCoeffs::fromArray (band == 0 ? AC::makeHighPass (sr, f, qs[i])
                                                                         : AC::makeLowPass (sr, f, qs[i]));
            return n;
        }

        const auto gain = juce::Decibels::decibelsToGain ((double) s.gainDb);
        const auto q = juce::jlimit (0.1, 18.0, (double) s.q);

        switch ((Type) s.type)
        {
            case Type::lowShelf:  out[0] = kc::BiquadCoeffs::fromArray (AC::makeLowShelf (sr, f, q, gain)); break;
            case Type::highShelf: out[0] = kc::BiquadCoeffs::fromArray (AC::makeHighShelf (sr, f, q, gain)); break;
            case Type::bell:
            default:              out[0] = kc::BiquadCoeffs::fromArray (AC::makePeakFilter (sr, f, q, gain)); break;
        }
        return 1;
    }
}
