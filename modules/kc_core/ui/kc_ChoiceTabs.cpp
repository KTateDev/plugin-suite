namespace kc
{

ChoiceTabs::ChoiceTabs (juce::StringArray i) : items (std::move (i)) {}

void ChoiceTabs::setItems (const juce::StringArray& i)
{
    items = i;
    selected = juce::jlimit (0, juce::jmax (0, items.size() - 1), selected);
    repaint();
}

void ChoiceTabs::bind (juce::RangedAudioParameter& param, juce::UndoManager* um)
{
    attachment = std::make_unique<juce::ParameterAttachment> (param, [this] (float value)
    {
        selected = juce::roundToInt (value);
        repaint();
    }, um);
    attachment->sendInitialUpdate();
}

void ChoiceTabs::unbind()
{
    attachment.reset();
}

void ChoiceTabs::setSelected (int index, juce::NotificationType notification)
{
    index = juce::jlimit (0, juce::jmax (0, items.size() - 1), index);
    if (index == selected)
        return;

    selected = index;
    repaint();

    if (attachment != nullptr)
        attachment->setValueAsCompleteGesture ((float) index);

    if (notification != juce::dontSendNotification && onChange)
        onChange (index);
}

int ChoiceTabs::indexAt (juce::Point<float> p) const
{
    if (items.isEmpty())
        return -1;
    const auto w = (float) getWidth() / (float) items.size();
    return juce::jlimit (0, items.size() - 1, (int) (p.x / w));
}

void ChoiceTabs::mouseDown (const juce::MouseEvent& e)  { setSelected (indexAt (e.position)); }
void ChoiceTabs::mouseMove (const juce::MouseEvent& e)  { const auto i = indexAt (e.position); if (i != hovered) { hovered = i; repaint(); } }
void ChoiceTabs::mouseExit (const juce::MouseEvent&)    { hovered = -1; repaint(); }

void ChoiceTabs::paint (juce::Graphics& g)
{
    if (items.isEmpty())
        return;

    const auto r = getLocalBounds().toFloat();
    const auto accent = paletteOf (*this).accent;
    const auto w = r.getWidth() / (float) items.size();
    const auto baseline = r.getBottom() - 1.5f;

    for (int i = 0; i < items.size(); ++i)
    {
        auto cell = juce::Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight() - 1.5f).reduced (2.0f, 0.0f);

        if (i == selected)
        {
            const auto rad = juce::jmin (12.0f, cell.getHeight() * 0.55f);
            juce::Path tab;
            tab.startNewSubPath (cell.getX(), cell.getBottom());
            tab.lineTo (cell.getX(), cell.getY() + rad);
            tab.quadraticTo (cell.getX(), cell.getY(), cell.getX() + rad, cell.getY());
            tab.lineTo (cell.getRight(), cell.getY());
            tab.lineTo (cell.getRight(), cell.getBottom());
            tab.closeSubPath();
            g.setColour (Theme::ink);
            g.fillPath (tab);

            g.setColour (Theme::lit (accent, 0.35f));
            Fonts::drawTracked (g, items[i], Fonts::heading (14.0f), cell, juce::Justification::centred, 0.16f);
        }
        else
        {
            g.setColour (i == hovered ? Theme::ink : Theme::textDim);
            Fonts::drawTracked (g, items[i], Fonts::heading (14.0f), cell, juce::Justification::centred, 0.16f);
        }
    }

    g.setColour (Theme::ink);
    g.fillRect (r.withTop (baseline).withHeight (1.5f));
}

} // namespace kc
