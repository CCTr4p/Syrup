#pragma once
#include "PluginProcessor.h"

class SyrupLNF : public juce::LookAndFeel_V4 {
public:
    SyrupLNF();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

class SyrupEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SyrupEditor(SyrupProcessor&);
    ~SyrupEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<SA> a; };
    struct Card { juce::String name, onId; juce::ToggleButton led; std::unique_ptr<BA> la; std::vector<std::unique_ptr<Knob>> knobs; juce::Rectangle<int> r; };
    struct Bubble { float x, y, r, s; };

    void timerCallback() override;
    void applyPreset(int index);

    SyrupProcessor& proc;
    SyrupLNF lnf;
    std::vector<std::unique_ptr<Card>> cards;
    juce::ComboBox keyBox, scaleBox, presetBox;
    std::unique_ptr<CA> keyA, scaleA;
    std::vector<Bubble> bubbles;
    float t = 0.f, lvl = 0.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SyrupEditor)
};
