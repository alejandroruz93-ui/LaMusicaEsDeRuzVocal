#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include <tuple>
#include "PluginProcessor.h"

// Skin analogico: negro y plateado, metal cepillado, perillas con puntos y medidor VU de aguja
struct BlackLookAndFeel : public juce::LookAndFeel_V4
{
    BlackLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (14.0f); }

private:
    juce::Image getKnobBase (float bodyRadius, float scale, bool hero);
    std::map<std::tuple<int, int, int>, juce::Image> knobCache;
};

class LaMusicaEsDeRuzVocalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LaMusicaEsDeRuzVocalEditor (LaMusicaEsDeRuzVocalProcessor&);
    ~LaMusicaEsDeRuzVocalEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob   { juce::Slider slider; juce::Label label; std::unique_ptr<SliderAtt> att; };
    struct Toggle { juce::ToggleButton button; std::unique_ptr<ButtonAtt> att; };
    struct Panel  { juce::String title; juce::Rectangle<int> bounds; Toggle* toggle = nullptr; std::vector<Knob*> knobs; std::vector<Toggle*> extraToggles; };

    LaMusicaEsDeRuzVocalProcessor& processor;
    BlackLookAndFeel laf;
    juce::ComboBox programBox;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<Panel> panels;
    juce::Rectangle<int> vuRect;
    float needle = 0.0f;
    juce::Image staticLayer;
    float staticScale = 1.0f;

    Knob*   addKnob   (const char* id, const juce::String& label, bool hero = false);
    Toggle* addToggle (const char* id, const juce::String& label);
    void rebuildStaticLayer();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaMusicaEsDeRuzVocalEditor)
};
