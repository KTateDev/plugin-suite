#pragma once

namespace kc
{

/** FFT spectrum for the displays. The audio thread pushes samples into a
    lock-free FIFO; the UI thread pulls them, runs the FFT and keeps a smoothed
    spectrum in dB. */
class SpectrumAnalyzer
{
public:
    static constexpr int fftOrder = 12;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numBins = fftSize / 2;

    SpectrumAnalyzer();

    void prepare (double sampleRate);

    /** Audio thread: pushes a mono mix of the buffer. Never blocks. */
    void push (const juce::AudioBuffer<float>&) noexcept;

    /** UI thread: processes any new audio. Returns true if the spectrum changed. */
    bool process();

    /** UI thread: smoothed level in dB at a frequency. */
    float getLevelAt (float frequency) const;

    double getSampleRate() const noexcept { return sampleRate.load(); }

private:
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };

    static constexpr int fifoSize = fftSize * 4;
    juce::AbstractFifo fifo { fifoSize };
    std::vector<float> fifoBuffer;

    std::vector<float> history, fftData, levels;
    int samplesSinceLastFft = 0;
    std::atomic<double> sampleRate { 44100.0 };
};

} // namespace kc
