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
    private:
        VECOTEXAudioProcessor& processor;
        juce::String title, subtitle;
        juce::OwnedArray<juce::Slider> sliders;
        juce::OwnedArray<juce::Label> labels;
        std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    };
    VECOTEXAudioProcessor& processor;
    juce::TabbedComponent tabs{juce::TabbedButtonBar::TabsAtTop};
    BoxPanel space, time, force;
    juce::Label brand, footer, mixLabel, outputLabel;
    juce::Slider masterMix, masterOutput;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment, outputAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VECOTEXAudioProcessorEditor)
};
