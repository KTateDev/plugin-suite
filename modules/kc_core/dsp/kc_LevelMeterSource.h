#pragma once

namespace kc
{

/** Lock-free peak collector. The audio thread pushes buffers, the UI thread
    consumes the highest peak seen since its last read. */
class LevelMeterSource
{
public:
    static constexpr int maxChannels = 2;

    void reset() noexcept
    {
        for (auto& p : peaks)
            p.store (0.0f, std::memory_order_relaxed);
    }

    /** Audio thread. */
    void push (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const auto numChannels = juce::jmin (buffer.getNumChannels(), maxChannels);
        numActiveChannels.store (numChannels, std::memory_order_relaxed);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto mag = buffer.getMagnitude (ch, 0, buffer.getNumSamples());
            auto& slot = peaks[(size_t) ch];
            auto prev = slot.load (std::memory_order_relaxed);

            while (mag > prev && ! slot.compare_exchange_weak (prev, mag, std::memory_order_relaxed))
            {
            }
        }
    }

    /** UI thread: returns the peak since the last call and clears it. */
    float consumePeak (int channel) noexcept
    {
        return peaks[(size_t) juce::jlimit (0, maxChannels - 1, channel)].exchange (0.0f, std::memory_order_relaxed);
    }

    int getNumChannels() const noexcept { return numActiveChannels.load (std::memory_order_relaxed); }

private:
    std::array<std::atomic<float>, maxChannels> peaks {};
    std::atomic<int> numActiveChannels { maxChannels };
};

} // namespace kc
