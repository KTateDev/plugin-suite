namespace kc
{

PresetBar::PresetBar (PluginProcessorBase& p) : processor (p)
{
    nameField.setJustification (juce::Justification::centred);
    nameField.setFont (Fonts::mono (15.0f));
    nameField.setColour (juce::TextEditor::backgroundColourId, Theme::glass);
    nameField.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    nameField.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    nameField.setColour (juce::TextEditor::textColourId, Theme::lite);
    nameField.setTextToShowWhenEmpty ("Name your preset", Theme::glassText);
    nameField.onReturnKey = [this]
    {
        if (processor.saveUserPreset (nameField.getText()))
            timerCallback();
        hideSaveField();
    };
    nameField.onEscapeKey = [this] { hideSaveField(); };
    nameField.onFocusLost = [this] { hideSaveField(); };
    addChildComponent (nameField);

    startTimerHz (6);
}

void PresetBar::showSaveField()
{
    nameField.setBounds (wellArea.reduced (28.0f, 4.0f).toNearestInt());
    nameField.setText (processor.getCurrentPresetName(), false);
    nameField.setVisible (true);
    nameField.grabKeyboardFocus();
    nameField.selectAll();
}

void PresetBar::hideSaveField()
{
    nameField.setVisible (false);
    repaint();
}

PresetBar::~PresetBar()
{
    stopTimer();
}

void PresetBar::resized()
{
    auto r = getLocalBounds().toFloat();
    wellArea = r.removeFromTop (30.0f);
    prevArea = wellArea.withWidth (26.0f);
    nextArea = wellArea.withTrimmedLeft (wellArea.getWidth() - 26.0f);

    r.removeFromTop (8.0f);
    auto row = r.removeFromTop (22.0f);
    slotAArea = row.removeFromLeft (28.0f);
    row.removeFromLeft (4.0f);
    slotBArea = row.removeFromLeft (28.0f);
    row.removeFromLeft (4.0f);
    copyArea = row.removeFromLeft (58.0f);
    redoArea = row.removeFromRight (30.0f);
    row.removeFromRight (4.0f);
    undoArea = row.removeFromRight (30.0f);
}

void PresetBar::timerCallback()
{
    const auto name = processor.getCurrentPresetName();
    const auto slot = processor.getActiveSlot();
    const auto canUndo = processor.getUndoManager().canUndo();
    const auto canRedo = processor.getUndoManager().canRedo();

    if (name != lastName || slot != lastSlot || canUndo != lastCanUndo || canRedo != lastCanRedo)
    {
        lastName = name; lastSlot = slot; lastCanUndo = canUndo; lastCanRedo = canRedo;
        repaint();
    }
}

PresetBar::Hit PresetBar::hitAt (juce::Point<float> p) const
{
    if (prevArea.contains (p))  return Hit::prev;
    if (nextArea.contains (p))  return Hit::next;
    if (wellArea.contains (p))  return Hit::well;
    if (slotAArea.contains (p)) return Hit::slotA;
    if (slotBArea.contains (p)) return Hit::slotB;
    if (copyArea.contains (p))  return Hit::copy;
    if (undoArea.contains (p))  return Hit::undo;
    if (redoArea.contains (p))  return Hit::redo;
    return Hit::none;
}

void PresetBar::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hitAt (e.position);
    if (h != hovered) { hovered = h; repaint(); }
}

void PresetBar::mouseExit (const juce::MouseEvent&)
{
    hovered = Hit::none;
    repaint();
}

void PresetBar::step (int delta)
{
    const auto n = processor.getNumFactoryPresets();
    if (n == 0)
        return;

    auto index = processor.getCurrentPresetIndex();
    index = index < 0 ? (delta > 0 ? 0 : n - 1) : (index + delta + n) % n;
    processor.loadFactoryPreset (index);
    timerCallback();
}

void PresetBar::showMenu()
{
    constexpr int userBase = 1000, saveId = 9001, folderId = 9002;

    juce::PopupMenu menu;
    const auto current = processor.getCurrentPresetIndex();
    const auto currentName = processor.getCurrentPresetName();

    menu.addSectionHeader ("FACTORY");
    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
        menu.addItem (i + 1, processor.getFactoryPresetName (i), true, i == current);

    const auto userPresets = processor.getUserPresets();
    if (! userPresets.isEmpty())
    {
        menu.addSectionHeader ("YOURS");
        for (int i = 0; i < userPresets.size(); ++i)
        {
            const auto name = userPresets[i].getFileNameWithoutExtension();
            menu.addItem (userBase + i, name, true, current < 0 && name == currentName);
        }
    }

    menu.addSeparator();
    menu.addItem (saveId, "Save Preset...");
    menu.addItem (folderId, "Open Presets Folder");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                        [safe = juce::Component::SafePointer<PresetBar> (this), userPresets] (int result)
                        {
                            if (safe == nullptr || result <= 0)
                                return;

                            auto& proc = safe->processor;
                            if (result == saveId)
                                safe->showSaveField();
                            else if (result == folderId)
                            {
                                proc.getUserPresetFolder().createDirectory();
                                proc.getUserPresetFolder().startAsProcess();
                            }
                            else if (result >= userBase)
                                proc.loadUserPreset (userPresets[result - userBase]);
                            else
                                proc.loadFactoryPreset (result - 1);

                            safe->timerCallback();
                        });
}

void PresetBar::mouseUp (const juce::MouseEvent& e)
{
    switch (hitAt (e.position))
    {
        case Hit::prev:  step (-1); break;
        case Hit::next:  step (1); break;
        case Hit::well:  showMenu(); break;
        case Hit::slotA: processor.switchToSlot (0); break;
        case Hit::slotB: processor.switchToSlot (1); break;
        case Hit::copy:  processor.copyActiveSlotToOther(); break;
        case Hit::undo:  processor.getUndoManager().undo(); break;
        case Hit::redo:  processor.getUndoManager().redo(); break;
        case Hit::none:  break;
    }
    timerCallback();
    repaint();
}

void PresetBar::drawPlate (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text,
                           bool active, bool enabled, Hit which)
{
    const auto accent = paletteOf (*this).accent;
    if (active)
    {
        g.setColour (Theme::ink);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (Theme::lit (accent, 0.35f));
    }
    else
    {
        g.setColour (Theme::ink.withAlpha (hovered == which && enabled ? 0.9f : 0.5f));
        g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 0.9f);
        g.setColour (Theme::ink.withAlpha (enabled ? 1.0f : 0.3f));
    }
    Fonts::drawTracked (g, text, Fonts::heading (13.0f), r, juce::Justification::centred, 0.12f);
}

void PresetBar::paint (juce::Graphics& g)
{
    const auto accent = paletteOf (*this).accent;

    auto glass = Paint::glassWell (g, wellArea, 3.0f);
    Paint::litText (g, processor.getCurrentPresetName().toUpperCase(), glass.reduced (26.0f, 0.0f), accent, 15.0f);

    auto arrow = [&] (juce::Rectangle<float> r, bool left, Hit which)
    {
        juce::Path tri;
        const auto c = r.getCentre();
        if (left) tri.addTriangle (c.x + 3, c.y - 4.5f, c.x + 3, c.y + 4.5f, c.x - 4, c.y);
        else      tri.addTriangle (c.x - 3, c.y - 4.5f, c.x - 3, c.y + 4.5f, c.x + 4, c.y);
        g.setColour (hovered == which ? Theme::lit (accent) : Theme::glassText);
        g.fillPath (tri);
    };
    arrow (prevArea, true, Hit::prev);
    arrow (nextArea, false, Hit::next);

    const auto slot = processor.getActiveSlot();
    drawPlate (g, slotAArea, "A", slot == 0, true, Hit::slotA);
    drawPlate (g, slotBArea, "B", slot == 1, true, Hit::slotB);
    drawPlate (g, copyArea, slot == 0 ? "A > B" : "B > A", false, true, Hit::copy);

    auto curl = [&] (juce::Rectangle<float> r, bool redo, bool enabled, Hit which)
    {
        drawPlate (g, r, {}, false, enabled, which);
        juce::Path p;
        const auto c = r.getCentre();
        const auto s = redo ? 1.0f : -1.0f;
        p.addCentredArc (c.x, c.y + 2.0f, 5.0f, 4.0f, 0.0f, -s * 1.9f, s * 0.4f, true);
        g.setColour (Theme::ink.withAlpha (enabled ? 1.0f : 0.3f));
        g.strokePath (p, juce::PathStrokeType (1.3f));
        const auto tip = juce::Point<float> (c.x + s * 4.6f, c.y - 1.5f);
        juce::Path head;
        head.addTriangle (tip.x - s * 3.0f, tip.y - 2.6f, tip.x + s * 1.2f, tip.y + 0.6f, tip.x - s * 3.2f, tip.y + 2.8f);
        g.fillPath (head);
    };
    curl (undoArea, false, processor.getUndoManager().canUndo(), Hit::undo);
    curl (redoArea, true,  processor.getUndoManager().canRedo(), Hit::redo);
}

} // namespace kc
