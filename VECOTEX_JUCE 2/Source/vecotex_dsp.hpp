#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vecotex {

struct Parameters {
    float form = 0.35f;       // decomposition / reconstruction depth
    float mutation = 0.45f;   // nonlinear deformation
    float density = 0.40f;    // sample-hold / micrograin density
    float movement = 0.25f;   // time-varying modulation
    float coupling = 0.35f;   // cross-influence between channels and engines
    float feedback = 0.12f;   // bounded internal feedback
    float chaos = 0.18f;      // deterministic stochastic variation
    float mix = 0.65f;        // wet/dry
    float output = 0.80f;     // output trim
};

class Processor {
public:
    void prepare(double sampleRate, int channels, int maxBlockSize);
    void reset();
    void setParameters(const Parameters& p);
    void process(float* const* channels, int numChannels, int numSamples);
    double sampleRate() const { return sampleRate_; }

private:
    float randomBipolar();
    float processOne(float x, int channel, float cross);
    static float clamp01(float x) { return std::max(0.0f, std::min(1.0f, x)); }

    double sampleRate_ = 44100.0;
    Parameters p_{};
    std::vector<std::vector<float>> delay_;
    std::vector<std::size_t> write_;
    std::vector<float> held_;
    std::vector<int> holdCounter_;
    std::vector<float> previous_;
    std::uint32_t rng_ = 0x6D2B79F5u;
    std::uint64_t clock_ = 0;
};

} // namespace vecotex
