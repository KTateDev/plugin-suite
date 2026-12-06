namespace kc
{

SpectrumAnalyzer::SpectrumAnalyzer()
    : fifoBuffer ((size_t) fifoSize, 0.0f),
      history ((size_t) fftSize, 0.0f),
      fftData ((size_t) fftSize * 2, 0.0f),
      levels ((size_t) numBins, -100.0f)
{
}

void SpectrumAnalyzer::prepare (double sr)
{
    sampleRate.store (sr);
}

void SpectrumAnalyzer::push (const juce::AudioBuffer<float>& buffer) noexcept
{
    const auto n = buffer.getNumSamples();
    const auto channels = buffer.getNumChannels();
    if (channels == 0)
        return;

    const auto scope = fifo.write (juce::jmin (n, fifo.getFreeSpace()));
    const auto gain = 1.0f / (float) channels;

    auto copy = [&] (int start, int count, int srcOffset)
    {
        for (int i = 0; i < count; ++i)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < channels; ++ch)
                sum += buffer.getReadPointer (ch)[srcOffset + i];
            fifoBuffer[(size_t) (start + i)] = sum * gain;
        }
    };

    copy (scope.startIndex1, scope.blockSize1, 0);
    copy (scope.startIndex2, scope.blockSize2, scope.blockSize1);
}

bool SpectrumAnalyzer::process()
{
    bool updated = false;
    constexpr int hop = fftSize / 4;

    while (fifo.getNumReady() > 0)
    {
        const auto scope = fifo.read (juce::jmin (fifo.getNumReady(), hop - samplesSinceLastFft));

        auto take = [&] (int start, int count)
        {
            if (count <= 0) return;
            std::move (history.begin() + count, history.end(), history.begin());
            std::copy (fifoBuffer.begin() + start, fifoBuffer.begin() + start + count, history.end() - count);
        };
        take (scope.startIndex1, scope.blockSize1);
        take (scope.startIndex2, scope.blockSize2);
        samplesSinceLastFft += scope.blockSize1 + scope.blockSize2;

        if (samplesSinceLastFft >= hop)
        {
            samplesSinceLastFft = 0;
            std::copy (history.begin(), history.end(), fftData.begin());
            std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
            window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
            fft.performFrequencyOnlyForwardTransform (fftData.data(), true);

            const auto norm = 4.0f / (float) fftSize; // Hann window gain compensation
            for (int i = 0; i < numBins; ++i)
            {
                const auto db = juce::Decibels::gainToDecibels (fftData[(size_t) i] * norm, -100.0f);
                auto& l = levels[(size_t) i];
                l = db > l ? l + (db - l) * 0.6f : l + (db - l) * 0.12f;
            }
            updated = true;
        }
    }

    return updated;
}

float SpectrumAnalyzer::getLevelAt (float frequency) const
{
    const auto binWidth = (float) (getSampleRate() / fftSize);
    const auto pos = frequency / binWidth;
    const auto i = juce::jlimit (1, numBins - 2, (int) pos);
    const auto frac = juce::jlimit (0.0f, 1.0f, pos - (float) i);

    // Take the max of neighbours in the high range so peaks don't vanish between bins
    const auto a = levels[(size_t) i], b = levels[(size_t) i + 1];
    return a + (b - a) * frac;
}

} // namespace kc
