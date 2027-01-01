#pragma once

#include <SDL3/SDL.h>
#include <array>
#include <cstddef>
#include <cstdint>

namespace sdl_demo {

struct TouchPoint {
    bool active = false;
    SDL_FingerID id = 0;
    float x = 0.5f;
    float y = 0.5f;
    float pressure = 1.0f;
    float age = 0.0f;
    float pulse = 0.0f;
};

class InputState {
public:
    static constexpr std::size_t kMaxPoints = 10;

    void handleEvent(const SDL_Event& event);
    void update(float dt);

    [[nodiscard]] const std::array<TouchPoint, kMaxPoints>& points() const noexcept { return points_; }
    [[nodiscard]] constexpr std::size_t maxPoints() const noexcept { return kMaxPoints; }
    [[nodiscard]] int activeCount() const noexcept;
    [[nodiscard]] bool hasTouch() const noexcept { return activeCount() > 0; }

private:
    TouchPoint* findById(SDL_FingerID id) noexcept;
    TouchPoint* findFreeSlot() noexcept;

    std::array<TouchPoint, kMaxPoints> points_{};
    bool mouseDown_ = false;
    int viewW_ = 1280;
    int viewH_ = 720;
};

} // namespace sdl_demo
