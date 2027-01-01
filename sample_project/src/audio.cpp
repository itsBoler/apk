#include "audio.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace sdl_demo {

namespace {
constexpr float kTwoPi = 6.28318530717958647692f;
// Minor pentatonic intervals across 2 octaves mapped along the X axis
constexpr std::array<float, 11> kScaleHz = {
    220.00f, 261.63f, 293.66f, 329.63f, 392.00f,
    440.00f, 523.25f, 587.33f, 659.25f, 783.99f, 880.00f
};
} // namespace

bool AudioSynth::init() {
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_F32;
    spec.channels = kChannels;
    spec.freq = kSampleRate;

    // On Android, SDL3 uses AAudio automatically (with OpenSL ES fallback).
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                        &spec,
                                        &AudioSynth::streamCallback,
                                        this);
    if (!stream_) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "SDL_OpenAudioDeviceStream failed: %s", SDL_GetError());
        return false;
    }

    if (!SDL_ResumeAudioStreamDevice(stream_)) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "SDL_ResumeAudioStreamDevice failed: %s", SDL_GetError());
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
        return false;
    }

    return true;
}

void AudioSynth::shutdown() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
}

void AudioSynth::setPaused(bool paused) {
    if (!stream_) return;
    if (paused) {
        SDL_PauseAudioStreamDevice(stream_);
    } else {
        SDL_ResumeAudioStreamDevice(stream_);
    }
}

void AudioSynth::updateFromTouches(const std::array<TouchPoint, InputState::kMaxPoints>& points,
                                   std::size_t count) {
    const std::size_t n = std::min(count, voices_.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto& pt = points[i];
        auto& v = voices_[i];
        if (pt.active) {
            const float idxF = std::clamp(pt.x, 0.0f, 0.9999f) * static_cast<float>(kScaleHz.size() - 1);
            const std::size_t idx = static_cast<std::size_t>(std::lround(idxF));
            const float baseFreq = kScaleHz[idx];
            const float gain = std::clamp((1.0f - pt.y) * 0.22f + 0.04f, 0.03f, 0.26f);
            v.freq.store(baseFreq, std::memory_order_relaxed);
            v.targetGain.store(gain, std::memory_order_relaxed);
            v.pan.store(std::clamp(pt.x, 0.0f, 1.0f), std::memory_order_relaxed);
            v.active.store(true, std::memory_order_relaxed);
        } else {
            v.targetGain.store(0.0f, std::memory_order_relaxed);
            v.active.store(false, std::memory_order_relaxed);
        }
    }
}

void SDLCALL AudioSynth::streamCallback(void* userdata,
                                        SDL_AudioStream* stream,
                                        int additionalAmount,
                                        int /*totalAmount*/) {
    if (!userdata || additionalAmount <= 0) return;

    auto* self = static_cast<AudioSynth*>(userdata);
    const int bytesPerFrame = static_cast<int>(sizeof(float) * kChannels);
    const int frames = additionalAmount / bytesPerFrame;
    if (frames <= 0) return;

    thread_local std::vector<float> buffer;
    buffer.resize(static_cast<std::size_t>(frames * kChannels));
    self->renderFrames(buffer.data(), frames);

    SDL_PutAudioStreamData(stream, buffer.data(), frames * bytesPerFrame);
}

void AudioSynth::renderFrames(float* out, int frameCount) {
    const float attack = 0.008f;
    const float release = 0.002f;

    for (int f = 0; f < frameCount; ++f) {
        float mixL = 0.0f;
        float mixR = 0.0f;

        for (auto& v : voices_) {
            const float target = v.targetGain.load(std::memory_order_relaxed);
            const float coeff = target > v.currentGain ? attack : release;
            v.currentGain += (target - v.currentGain) * coeff;

            if (v.currentGain < 0.0004f) continue;

            const float freq = v.freq.load(std::memory_order_relaxed);
            const float pan = v.pan.load(std::memory_order_relaxed);
            const float sample = (std::sin(v.phase) * 0.78f + std::sin(v.phase * 2.0f) * 0.22f)
                               * v.currentGain;

            v.phase += (kTwoPi * freq) / static_cast<float>(kSampleRate);
            if (v.phase >= kTwoPi) v.phase -= kTwoPi;

            mixL += sample * std::sqrt(1.0f - pan);
            mixR += sample * std::sqrt(pan);
        }

        // Soft saturation limiter prevents clipping on 10-finger chords
        out[f * 2] = std::tanh(mixL);
        out[f * 2 + 1] = std::tanh(mixR);
    }
}

} // namespace sdl_demo
