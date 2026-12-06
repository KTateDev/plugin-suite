#pragma once

namespace kc
{

/** Normalised biquad coefficients (a0 = 1). Allocation-free, safe on the audio thread. */
struct BiquadCoeffs
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    static BiquadCoeffs fromArray (const std::array<double, 6>& c) noexcept
    {
        const auto inv = 1.0 / c[3];
        return { c[0] * inv, c[1] * inv, c[2] * inv, c[4] * inv, c[5] * inv };
    }

    static BiquadCoeffs identity() noexcept { return {}; }

    /** Linear magnitude at a frequency. */
    double magnitude (double freq, double sampleRate) const noexcept
    {
        const auto w = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto num = b0 + b1 * z1 + b2 * z2;
        const auto den = 1.0 + a1 * z1 + a2 * z2;
        return std::abs (num / den);
    }
};

/** Transposed direct form II biquad, one channel. */
struct Biquad
{
    BiquadCoeffs c;
    double s1 = 0, s2 = 0;

    void reset() noexcept { s1 = s2 = 0; }

    float process (float xf) noexcept
    {
        const auto x = (double) xf;
        const auto y = c.b0 * x + s1;
        s1 = c.b1 * x - c.a1 * y + s2;
        s2 = c.b2 * x - c.a2 * y;
        return (float) y;
    }
};

/** Simple one-pole filter (6 dB/oct), handy for tone controls and detectors. */
struct OnePole
{
    float a = 0.0f, z = 0.0f;

    void setCutoff (float hz, double sampleRate) noexcept
    {
        a = (float) std::exp (-juce::MathConstants<double>::twoPi * hz / sampleRate);
    }

    float lowpass (float x) noexcept  { z = x + a * (z - x); return z; }
    float highpass (float x) noexcept { return x - lowpass (x); }
    void reset() noexcept { z = 0.0f; }
};

} // namespace kc
