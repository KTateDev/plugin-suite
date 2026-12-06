namespace kc
{

/** The traced artwork, parsed once and shared. */
struct CranePaths
{
    CranePaths()
    {
        for (const auto& layer : CraneArt::layers)
        {
            auto p = juce::Drawable::parseSVGPath (layer.path);
            p.setUsingNonZeroWinding (false);   // traced outlines include holes
            layers.push_back ({ layer.slot, std::move (p) });
        }
    }

    std::vector<std::pair<CraneArt::Slot, juce::Path>> layers;
};

CraneLogo::CraneLogo (Palette p) : palette (p)
{
    setInterceptsMouseClicks (false, false);
}

void CraneLogo::paint (juce::Graphics& g)
{
    draw (g, getLocalBounds().toFloat(), palette);
}

void CraneLogo::draw (juce::Graphics& g, juce::Rectangle<float> area, Palette pal)
{
    juce::SharedResourcePointer<CranePaths> art;

    const juce::Rectangle<float> artBounds (0.0f, 0.0f, CraneArt::width, CraneArt::height);
    const auto t = juce::RectanglePlacement (juce::RectanglePlacement::centred).getTransformToFit (artBounds, area);

    auto colourFor = [&pal] (CraneArt::Slot slot)
    {
        switch (slot)
        {
            case CraneArt::Slot::ink:       return Theme::ink;
            case CraneArt::Slot::cream:     return Theme::cream;
            case CraneArt::Slot::accent:    return pal.accent;
            case CraneArt::Slot::secondary: return pal.secondary;
            case CraneArt::Slot::lens:      return juce::Colour (0xff9b9a9e);
        }
        return Theme::ink;
    };

    for (const auto& [slot, path] : art->layers)
    {
        g.setColour (colourFor (slot));
        g.fillPath (path, t);
    }

    // Vintage print grain over the artwork only (the first layer is the full silhouette)
    if (! art->layers.empty())
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (art->layers.front().second, t);
        Paint::grain (g, area, 0.8f);
    }
}

} // namespace kc
