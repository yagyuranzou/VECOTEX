#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
std::unique_ptr<juce::RangedAudioParameter> makeParam(const char* id, const char* name,
                                                       float def, float min = 0.0f, float max = 1.0f)
{
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
        juce::NormalisableRange<float>(min, max, 0.001f), def);
}
inline float sat(float x) noexcept { return std::tanh(x); }
}

VECOTEXAudioProcessor::VECOTEXAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "VECOTEX_STATE", createParameterLayout())
{}

juce::AudioProcessorValueTreeState::ParameterLayout VECOTEXAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    // SPACEBOX
    p.add(makeParam("space_position", "Position", 0.50f));
    p.add(makeParam("space_width", "Width", 0.65f));
    p.add(makeParam("space_depth", "Depth", 0.25f));
    p.add(makeParam("space_motion", "Motion", 0.15f));
    p.add(makeParam("space_density", "Density", 0.30f));
    // TIMEBOX (the original Timebox >01 engine)
    p.add(makeParam("time_form", "Form", 0.35f));
    p.add(makeParam("time_mutation", "Mutation", 0.45f));
    p.add(makeParam("time_density", "Density", 0.40f));
    p.add(makeParam("time_movement", "Movement", 0.25f));
    p.add(makeParam("time_coupling", "Coupling", 0.35f));
    p.add(makeParam("time_feedback", "Feedback", 0.12f));
    p.add(makeParam("time_chaos", "Chaos", 0.18f));
    // FORCEBOX
    p.add(makeParam("force_pressure", "Pressure", 0.25f));
    p.add(makeParam("force_tension", "Tension", 0.20f));
    p.add(makeParam("force_impact", "Impact", 0.10f));
    p.add(makeParam("force_resistance", "Resistance", 0.30f));
    p.add(makeParam("force_instability", "Instability", 0.12f));
    // Master
    p.add(makeParam("master_mix", "Mix", 0.65f));
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"master_output", 1},
        "Output", juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f), -3.0f));
    return p;
}

float VECOTEXAudioProcessor::value(const char* id) const
{
    if (auto* v = parameters.getRawParameterValue(id)) return v->load();
    return 0.0f;
}

void VECOTEXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate_ = sampleRate;
    const int channels = juce::jmax(1, getTotalNumOutputChannels());
    timebox_.prepare(sampleRate, channels, samplesPerBlock);
    dryBuffer_.setSize(channels, juce::jmax(samplesPerBlock, 65536), false, false, true);
    sampleClock_ = 0;
    const auto delaySize = static_cast<std::size_t>(juce::jmax(2048.0, sampleRate * 0.35));
    spaceDelay_.assign(static_cast<std::size_t>(channels), std::vector<float>(delaySize, 0.0f));
    spaceWrite_.assign(static_cast<std::size_t>(channels), 0);
}

void VECOTEXAudioProcessor::releaseResources()
{
    timebox_.reset();
    for (auto& channel : spaceDelay_) std::fill(channel.begin(), channel.end(), 0.0f);
}

bool VECOTEXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out == layouts.getMainInputChannelSet();
}

void VECOTEXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(buffer.getNumChannels(), static_cast<int>(spaceDelay_.size()));
    const int samples = buffer.getNumSamples();
    if (channels < 1 || samples > dryBuffer_.getNumSamples()) return;
    for (int ch = 0; ch < channels; ++ch)
        dryBuffer_.copyFrom(ch, 0, buffer, ch, 0, samples);

    vecotex::Parameters tp;
    tp.form = value("time_form"); tp.mutation = value("time_mutation");
    tp.density = value("time_density"); tp.movement = value("time_movement");
    tp.coupling = value("time_coupling"); tp.feedback = value("time_feedback");
    tp.chaos = value("time_chaos"); tp.mix = 1.0f; tp.output = 0.82f;
    timebox_.setParameters(tp);

    float* writePtrs[2] = { buffer.getWritePointer(0), channels > 1 ? buffer.getWritePointer(1) : buffer.getWritePointer(0) };
    timebox_.process(writePtrs, channels, samples);

    const float position = value("space_position");
    const float width = value("space_width");
    const float depth = value("space_depth");
    const float motion = value("space_motion");
    const float density = value("space_density");
    const float pressure = value("force_pressure");
    const float tension = value("force_tension");
    const float impact = value("force_impact");
    const float resistance = value("force_resistance");
    const float instability = value("force_instability");
    const float mix = value("master_mix");
    const float outputGain = juce::Decibels::decibelsToGain(value("master_output"));

    for (int n = 0; n < samples; ++n)
    {
        const float lfo = std::sin(juce::MathConstants<float>::twoPi *
            (0.08f + motion * 0.9f) * static_cast<float>(sampleClock_ + static_cast<std::uint64_t>(n)) / static_cast<float>(currentSampleRate_));
        float inL = buffer.getSample(0, n);
        float inR = channels > 1 ? buffer.getSample(1, n) : inL;
        const float mid = 0.5f * (inL + inR);
        const float side = 0.5f * (inL - inR);

        // SPACEBOX: variable short reflections, stereo position and width.
        const float delayMs = 4.0f + depth * (25.0f + 180.0f * density) * (0.75f + 0.25f * lfo);
        const auto delaySamples = static_cast<std::size_t>(juce::jlimit(1.0,
            static_cast<double>(spaceDelay_[0].size() - 2), delayMs * 0.001 * currentSampleRate_));
        float delayedL = 0.0f, delayedR = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& ring = spaceDelay_[static_cast<std::size_t>(ch)];
            auto& wp = spaceWrite_[static_cast<std::size_t>(ch)];
            const float x = ch == 0 ? inL : inR;
            const auto rp = (wp + ring.size() - delaySamples) % ring.size();
            const float d = ring[rp];
            ring[wp] = x + d * depth * 0.28f;
            wp = (wp + 1) % ring.size();
            if (ch == 0) delayedL = d; else delayedR = d;
        }
        float spaceL = mid + (side * (0.25f + width * 1.5f)) + delayedL * depth;
        float spaceR = mid - (side * (0.25f + width * 1.5f)) + delayedR * depth;
        const float pan = (position - 0.5f) * 0.8f;
        spaceL *= juce::jlimit(0.0f, 1.5f, 1.0f - pan);
        spaceR *= juce::jlimit(0.0f, 1.5f, 1.0f + pan);

        // FORCEBOX: pressure, tension, transient impact and resistance.
        const float drive = 1.0f + pressure * 8.0f + tension * 5.0f;
        const float transient = (spaceL - inL) * impact * 3.0f;
        float forceL = sat((spaceL + transient) * drive);
        float forceR = sat((spaceR - transient) * drive);
        const float resistanceMix = resistance * 0.65f;
        forceL = forceL * (1.0f - resistanceMix) + sat(inL * (1.0f + resistance * 2.0f)) * resistanceMix;
        forceR = forceR * (1.0f - resistanceMix) + sat(inR * (1.0f + resistance * 2.0f)) * resistanceMix;
        const float wobble = 1.0f - instability * (0.08f + 0.05f * lfo);
        forceL *= wobble; forceR *= (2.0f - wobble);

        const float wetL = forceL;
        const float wetR = channels > 1 ? forceR : 0.5f * (forceL + forceR);
        const float dryL = dryBuffer_.getSample(0, n);
        const float dryR = channels > 1 ? dryBuffer_.getSample(1, n) : dryL;
        buffer.setSample(0, n, juce::jlimit(-1.0f, 1.0f, ((dryL * (1.0f - mix)) + wetL * mix) * outputGain));
        if (channels > 1)
            buffer.setSample(1, n, juce::jlimit(-1.0f, 1.0f, ((dryR * (1.0f - mix)) + wetR * mix) * outputGain));
    }
    sampleClock_ += static_cast<std::uint64_t>(samples);
}

juce::AudioProcessorEditor* VECOTEXAudioProcessor::createEditor() { return new VECOTEXAudioProcessorEditor(*this); }

void VECOTEXAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VECOTEXAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VECOTEXAudioProcessor(); }
