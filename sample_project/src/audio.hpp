#pragma once

#include "input.hpp"

#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <cstddef>

namespace sdl_demo {

struct SynthVoice {
    std::atomic<bool> active{false};
    std::atomic<float> freq{261.63f};
    std::atomic<float> targetGain{0.0f};
    std::atomic<float> pan{0.5f};
    float currentGain = 0.0f;
    float phase = 0.0f;
};

class AudioSynth {
public:
    static constexpr int kSampleRate = 48000;
    static constexpr int kChannels = 2;

    bool init();
    void shutdown();
    void setPaused(bool paused);
    void updateFromTouches(const std::array<TouchPoint, InputState::kMaxPoints>& points,
                           std::size_t count);

private:
    static void SDLCALL streamCallback(void* userdata,
                                       SDL_AudioStream* stream,
                                       int additionalAmount,
                                       int totalAmount);

    void renderFrames(float* out, int frameCount);

    SDL_AudioStream* stream_ = nullptr;
    std::array<SynthVoice, InputState::kMaxPoints> voices_{};
};

} // namespace sdl_demo
