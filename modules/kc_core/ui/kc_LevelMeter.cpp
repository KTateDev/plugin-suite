namespace kc
{

LevelMeter::LevelMeter (LevelMeterSource& s, const juce::String& captionText)
    : source (s), caption (captionText)
{
    levelDb.fill (minDb);
    startTimerHz (30);
}

LevelMeter::~LevelMeter()
{
    stopTimer();
}

void LevelMeter::timerCallback()
{
    constexpr float decayPerFrameDb = 1.5f; // ~45 dB/s at 30 fps

    for (int ch = 0; ch < LevelMeterSource::maxChannels; ++ch)
    {
        const auto peakDb = juce::Decibels::gainToDecibels (source.consumePeak (ch), minDb);
        auto& level = levelDb[(size_t) ch];
        level = peakDb > level ? peakDb : juce::jmax (minDb, level - decayPerFrameDb);
    }

    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    g.setColour (Theme::textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (caption, area.removeFromBottom (16.0f), juce::Justification::centred);

    area.removeFromBottom (4.0f);

    const auto numChannels = juce::jmax (1, source.getNumChannels());
    const auto gap         = 3.0f;
    const auto barWidth    = (area.getWidth() - gap * (float) (numChannels - 1)) / (float) numChannels;

    const auto zeroDbY = area.getY() + area.getHeight() * (1.0f - juce::jmap (0.0f, minDb, maxDb, 0.0f, 1.0f));

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto bar = juce::Rectangle<float> (area.getX() + (float) ch * (barWidth + gap), area.getY(),
                                           barWidth, area.getHeight());

        g.setColour (Theme::panel);
        g.fillRoundedRectangle (bar, 2.0f);

        const auto db         = juce::jlimit (minDb, maxDb, levelDb[(size_t) ch]);
        const auto proportion = juce::jmap (db, minDb, maxDb, 0.0f, 1.0f);
        const auto filled     = bar.withTop (bar.getBottom() - bar.getHeight() * proportion);

        g.setColour (db > 0.0f ? Theme::meterHigh : db > -6.0f ? Theme::meterMid : Theme::meterLow);
        g.fillRoundedRectangle (filled, 2.0f);
    }

    // 0 dB tick
    g.setColour (Theme::textDim.withAlpha (0.6f));
    g.drawHorizontalLine ((int) zeroDbY, area.getX(), area.getRight());
}

} // namespace kc
