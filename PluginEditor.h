#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

struct RRLookAndFeel : juce::LookAndFeel_V4
{
    RRLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

// Fixed design coordinates; the editor scales it to the window.
class Canvas : public juce::Component, private juce::Timer
{
public:
    explicit Canvas (VocalEqProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool compact = false, expanded = false;
    std::function<void()> onViewChanged;

private:
    void timerCallback() override;
    void updateTabs();
    void drawMeter (juce::Graphics&, juce::Rectangle<int>, float db, bool clipped);
    void drawModule (juce::Graphics&, juce::Rectangle<int>, int index);

    VocalEqProcessor& proc;
    juce::Slider inKnob, outKnob;
    juce::ComboBox channelBox;
    juce::TextButton bypassTop { "BYPASS" }, bypassSide { "BYPASS" },
                     compactButton { "COMPACT" }, expandButton { "EXPAND EQ" },
                     tabs[3] { juce::TextButton { "VOCAL FILTER" }, juce::TextButton { "HARMONIC EXCITER" },
                               juce::TextButton { "DE-ESSER" } };
    juce::AudioProcessorValueTreeState::SliderAttachment inAtt, outAtt;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassTopAtt, bypassSideAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> channelAtt;

    juce::Rectangle<int> header, eqPanel, sidePanel, moduleArea, meterArea[4];
    float level[4] { -60, -60, -60, -60 };
    bool clip[4] {};
    int tab = 0;
};

class VocalEqEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalEqEditor (VocalEqProcessor&);
    ~VocalEqEditor() override { setLookAndFeel (nullptr); }
    void resized() override;

private:
    juce::Point<int> baseSize() const;
    void applyViewMode (int width);

    VocalEqProcessor& proc;
    RRLookAndFeel lnf;
    Canvas canvas;
};
