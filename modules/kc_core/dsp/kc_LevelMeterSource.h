#pragma once

namespace kc
{

/** Lock-free level collector. The audio thread pushes buffers; the UI thread
    reads the peak and the mean-square energy accumulated since its last read. */
class LevelMeterSource
{
public:
    void reset() noexcept
    {
        peak.store (0.0f, std::memory_order_relaxed);
        sumSquares.store (0.0f, std::memory_order_relaxed);
        numSamples.store (0, std::memory_order_relaxed);
    }

    /** Audio thread. Channels are combined (loudest wins). */
    void push (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const auto numChannels = buffer.getNumChannels();
        const auto n = buffer.getNumSamples();
        if (numChannels == 0 || n == 0)
            return;

        float blockPeak = 0.0f, blockSq = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            blockPeak = juce::jmax (blockPeak, buffer.getMagnitude (ch, 0, n));
            const auto rms = buffer.getRMSLevel (ch, 0, n);
            blockSq = juce::jmax (blockSq, rms * rms);
        }

        auto prev = peak.load (std::memory_order_relaxed);
        while (blockPeak > prev && ! peak.compare_exchange_weak (prev, blockPeak, std::memory_order_relaxed)) {}

        // Approximate accumulation; exactness doesn't matter for a meter.
        sumSquares.store (sumSquares.load (std::memory_order_relaxed) + blockSq * (float) n, std::memory_order_relaxed);
        numSamples.fetch_add (n, std::memory_order_relaxed);
    }

    /** UI thread: peak since last call (linear), then cleared. */
    float consumePeak() noexcept { return peak.exchange (0.0f, std::memory_order_relaxed); }

    /** UI thread: RMS since last call (linear), or -1 if no audio arrived. */
    float consumeRms() noexcept
    {
        const auto count = numSamples.exchange (0, std::memory_order_relaxed);
        const auto sq = sumSquares.exchange (0.0f, std::memory_order_relaxed);
        return count > 0 ? std::sqrt (sq / (float) count) : -1.0f;
    }

private:
    std::atomic<float> peak { 0.0f };
    std::atomic<float> sumSquares { 0.0f };
    std::atomic<int> numSamples { 0 };
};

} // namespace kc
