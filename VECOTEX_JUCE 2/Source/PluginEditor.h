#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <vector>

class VECOTEXAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit VECOTEXAudioProcessorEditor(VECOTEXAudioProcessor&);
    ~VECOTEXAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class BoxPanel final : public juce::Component
    {
    public:
        BoxPanel(VECOTEXAudioProcessor&, const juce::String&, const juce::StringArray&, const juce::StringArray&, juce::Colour);
        void resized() override;
        void paint(juce::Graphics&) override;

    private:
        class RotaryLookAndFeel final : public juce::LookAndFeel_V4
        {
        public:
            void drawRotarySlider(juce::Graphics&, int, int, int, int,
                                  float, float, float, juce::Slider&) override;
            juce::Label* createSliderTextBox(juce::Slider&) override;
            void setAccentColour(juce::Colour colour) { accentColour = colour; }
        private:
            juce::Colour accentColour { 0xff7ac14e };
        };

        VECOTEXAudioProcessor& processor;
        juce::String title;
        juce::Colour accentColour;
        RotaryLookAndFeel rotaryLookAndFeel;
        juce::OwnedArray<juce::Slider> sliders;
        juce::OwnedArray<juce::Label> labels;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    };

    class TabLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                                  bool, bool) override {}
        void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override {}
    };

    class MasterLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        void drawLinearSlider(juce::Graphics&, int, int, int, int,
                              float, float, float, juce::Slider::SliderStyle,
                              juce::Slider&) override;
        juce::Label* createSliderTextBox(juce::Slider&) override;
    };

    void showBox(int index);

    VECOTEXAudioProcessor& processor;
    std::array<juce::Image, 3> illustratorArtwork;
    BoxPanel space, time, force;
    juce::TextButton spaceButton, timeButton, forceButton;
    TabLookAndFeel tabLookAndFeel;
    MasterLookAndFeel masterLookAndFeel;
    juce::Slider masterMix, masterOutput;
    juce::Label mixLabel, outputLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment, outputAttachment;
    int activeBox = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VECOTEXAudioProcessorEditor)
};
