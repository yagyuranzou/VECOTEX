#pragma once
#include <JuceHeader.h>
#include "vecotex_dsp.hpp"
#include <memory>
#include <vector>

class VECOTEXAudioProcessor final : public juce::AudioProcessor
{
public:
    VECOTEXAudioProcessor();
    ~VECOTEXAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    float value(const char* id) const;
    vecotex::Processor timebox_;
    std::vector<std::vector<float>> spaceDelay_;
    std::vector<std::size_t> spaceWrite_;
    juce::AudioBuffer<float> dryBuffer_;
    std::uint64_t sampleClock_ = 0;
    double currentSampleRate_ = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VECOTEXAudioProcessor)
};
