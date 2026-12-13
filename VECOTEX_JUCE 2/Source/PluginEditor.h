#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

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
        BoxPanel(VECOTEXAudioProcessor&, const juce::String&, const juce::StringArray&);
        void resized() override;
        void paint(juce::Graphics&) override;
        void applyPixelTypeface(juce::Typeface::Ptr);

    private:
        class RotaryLookAndFeel final : public juce::LookAndFeel_V4
        {
        public:
            void drawRotarySlider(juce::Graphics&, int, int, int, int,
                                  float, float, float, juce::Slider&) override;
            juce::Font getLabelFont(juce::Label&) override;
        };

        VECOTEXAudioProcessor& processor;
        juce::String title;
        RotaryLookAndFeel rotaryLookAndFeel;
        juce::OwnedArray<juce::Slider> sliders;
        juce::OwnedArray<juce::Label> labels;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    };

    void showBox(int index);
    void styleBoxButton(juce::TextButton&, bool selected);

    VECOTEXAudioProcessor& processor;
    BoxPanel space, time, force;
    juce::TextButton spaceButton, timeButton, forceButton;
    std::unique_ptr<juce::Drawable> brandMark;
    juce::Label brand, byline, footerLeft, footerMiddle, footerMark, mixLabel, outputLabel;
    juce::Slider masterMix, masterOutput;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment, outputAttachment;
    int activeBox = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VECOTEXAudioProcessorEditor)
};
