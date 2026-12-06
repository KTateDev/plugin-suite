#pragma once

#include "EqProcessor.h"

/** Analyzer + EQ curve with draggable band nodes. */
class EqScope final : public kc::Scope,
                      private juce::Timer
{
public:
    explicit EqScope (EqProcessor&);
    ~EqScope() override;

    std::function<void (int)> onBandSelected;
    void setSelectedBand (int band) { selected = band; repaint(); }

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static constexpr float minDb = -18.0f, maxDb = 18.0f;

private:
    void paintGlass (juce::Graphics&, juce::Rectangle<float> glass) override;
    void timerCallback() override;

    float xForFreq (float f) const;
    float freqForX (float x) const;
    float yForDb (float db) const;
    float dbForY (float y) const;
    juce::Point<float> nodePosition (int band) const;
    int bandAt (juce::Point<float>) const;
    void setParam (const juce::String& id, float value);

    EqProcessor& processor;
    int selected = 2, dragging = -1;
    juce::Path spectrumPath;
};

class EqEditor final : public kc::PluginEditorBase
{
public:
    explicit EqEditor (EqProcessor&);

private:
    void layoutContent (juce::Rectangle<int> area) override;
    void selectBand (int band);

    EqProcessor& eq;
    EqScope scope;
    kc::ChoiceTabs bandTabs, typeTabs;
    kc::Knob freqKnob, gainKnob, qKnob, outputKnob;
    kc::Switch bandOn, bypass;
    kc::VUMeter inMeter, outMeter;
    int selectedBand = 2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EqEditor)
};
