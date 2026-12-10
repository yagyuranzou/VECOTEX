#include "vecotex_dsp.hpp"

namespace vecotex {
namespace {
constexpr float pi = 3.14159265358979323846f;
inline float softClip(float x) { return std::tanh(x); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
}

void Processor::prepare(double sampleRate, int channels, int) {
    sampleRate_ = std::max(8000.0, sampleRate);
    channels = std::max(1, std::min(2, channels));
    const auto length = static_cast<std::size_t>(std::max(2048.0, sampleRate_ * 0.18));
    delay_.assign(static_cast<std::size_t>(channels), std::vector<float>(length, 0.0f));
    write_.assign(static_cast<std::size_t>(channels), 0);
    held_.assign(static_cast<std::size_t>(channels), 0.0f);
    holdCounter_.assign(static_cast<std::size_t>(channels), 0);
    previous_.assign(static_cast<std::size_t>(channels), 0.0f);
    reset();
}

void Processor::reset() {
    for (auto& d : delay_) std::fill(d.begin(), d.end(), 0.0f);
    std::fill(write_.begin(), write_.end(), 0);
    std::fill(held_.begin(), held_.end(), 0.0f);
    std::fill(holdCounter_.begin(), holdCounter_.end(), 0);
    std::fill(previous_.begin(), previous_.end(), 0.0f);
    rng_ = 0x6D2B79F5u;
    clock_ = 0;
}

void Processor::setParameters(const Parameters& p) {
    p_.form = clamp01(p.form); p_.mutation = clamp01(p.mutation);
    p_.density = clamp01(p.density); p_.movement = clamp01(p.movement);
    p_.coupling = clamp01(p.coupling); p_.feedback = clamp01(p.feedback);
    p_.chaos = clamp01(p.chaos); p_.mix = clamp01(p.mix);
    p_.output = clamp01(p.output);
}

float Processor::randomBipolar() {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return (static_cast<float>(rng_) / 2147483647.5f) - 1.0f;
}

float Processor::processOne(float x, int ch, float cross) {
    auto& ring = delay_[static_cast<std::size_t>(ch)];
    auto& wp = write_[static_cast<std::size_t>(ch)];
    const float phase = static_cast<float>(clock_ % 1000000u) / 1000000.0f;
    const float lfo = std::sin(2.0f * pi * (0.07f + p_.movement * 2.3f) *
                               static_cast<float>(clock_) / static_cast<float>(sampleRate_));

    // Temporal decomposition: variable short read head with interpolated delay.
    const float delayMs = 2.0f + 105.0f * p_.form * (0.5f + 0.5f * lfo);
    const float delaySamples = std::min(static_cast<float>(ring.size() - 2), delayMs * 0.001f * static_cast<float>(sampleRate_));
    const float readPos = static_cast<float>(wp) - delaySamples;
    const auto i0 = static_cast<std::size_t>((static_cast<long long>(std::floor(readPos)) + static_cast<long long>(ring.size()) * 2) % static_cast<long long>(ring.size()));
    const auto i1 = (i0 + 1) % ring.size();
    const float frac = readPos - std::floor(readPos);
    const float delayed = lerp(ring[i0], ring[i1], frac);

    // Density controls a sample-and-hold layer; clock remains deterministic.
    const int holdLength = 1 + static_cast<int>((1.0f - p_.density) * 95.0f);
    if (holdCounter_[static_cast<std::size_t>(ch)] <= 0) {
        held_[static_cast<std::size_t>(ch)] = x;
        holdCounter_[static_cast<std::size_t>(ch)] = holdLength;
    }
    --holdCounter_[static_cast<std::size_t>(ch)];
    const float granular = held_[static_cast<std::size_t>(ch)];

    // Nonlinear mutation: fold + asymmetric waveshape + bounded stochastic drift.
    const float drive = 1.0f + p_.mutation * 13.0f;
    float folded = std::sin((x + delayed * p_.feedback * 2.2f + cross * p_.coupling * 0.7f) * drive);
    const float shaped = softClip((folded * (1.0f - p_.form * 0.35f) + granular * p_.form * 0.35f) * (1.0f + p_.mutation * 2.0f));
    const float noise = randomBipolar() * p_.chaos * p_.mutation * 0.12f;

    // Recombination: blend original, deconstructed and mutated paths.
    const float reconstructed = lerp(shaped, delayed, p_.form * 0.42f) + noise;
    const float wet = softClip(reconstructed * (1.0f + p_.coupling * 0.8f));
    ring[wp] = std::max(-1.5f, std::min(1.5f, x + wet * p_.feedback * 0.72f));
    wp = (wp + 1) % ring.size();
    previous_[static_cast<std::size_t>(ch)] = wet;
    (void)phase;
    return wet;
}

void Processor::process(float* const* channels, int numChannels, int numSamples) {
    if (delay_.empty() || !channels || numSamples <= 0) return;
    const int count = std::min(numChannels, static_cast<int>(delay_.size()));
    for (int n = 0; n < numSamples; ++n, ++clock_) {
        const float left = channels[0][n];
        const float right = count > 1 ? channels[1][n] : left;
        const float crossL = count > 1 ? previous_[1] : previous_[0];
        const float crossR = count > 1 ? previous_[0] : previous_[0];
        const float wetL = processOne(left, 0, crossL);
        const float wetR = count > 1 ? processOne(right, 1, crossR) : wetL;
        const float gain = 0.05f + p_.output * 1.15f;
        channels[0][n] = std::max(-1.0f, std::min(1.0f, lerp(left, wetL, p_.mix) * gain));
        if (count > 1) channels[1][n] = std::max(-1.0f, std::min(1.0f, lerp(right, wetR, p_.mix) * gain));
    }
}

} // namespace vecotex
