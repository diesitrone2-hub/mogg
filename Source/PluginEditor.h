#pragma once

#include "PluginProcessor.h"

class VintageLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VintageLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};

class TriMoogEditor : public juce::AudioProcessorEditor
{
public:
    explicit TriMoogEditor (TriMoogProcessor&);
    ~TriMoogEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };

    struct Combo
    {
        juce::ComboBox c;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> a;
    };

    struct Section
    {
        juce::String name;
        juce::Rectangle<int> r;
    };

    void addKnob (const juce::String& id, const juce::String& text, int x, int y);
    void addCombo (const juce::String& id, const juce::String& text, int x, int y, int w);

    TriMoogProcessor& proc;
    VintageLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Combo>> combos;
    std::vector<Section> sections;

    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriMoogEditor)
};
