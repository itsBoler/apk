#include "input.hpp"

#include <algorithm>
#include <cmath>

namespace sdl_demo {

namespace {
constexpr SDL_FingerID kMouseFingerId = static_cast<SDL_FingerID>(999901);
}

TouchPoint* InputState::findById(SDL_FingerID id) noexcept {
    for (auto& pt : points_) {
        if (pt.active && pt.id == id) return &pt;
    }
    return nullptr;
}

TouchPoint* InputState::findFreeSlot() noexcept {
    for (auto& pt : points_) {
        if (!pt.active) return &pt;
    }
    return nullptr;
}

void InputState::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESIZED:
            viewW_ = std::max(1, event.window.data1);
            viewH_ = std::max(1, event.window.data2);
            break;

        case SDL_EVENT_FINGER_DOWN: {
            TouchPoint* slot = findById(event.tfinger.fingerID);
            if (!slot) slot = findFreeSlot();
            if (slot) {
                slot->active = true;
                slot->id = event.tfinger.fingerID;
                slot->x = std::clamp(event.tfinger.x, 0.0f, 1.0f);
                slot->y = std::clamp(event.tfinger.y, 0.0f, 1.0f);
                slot->pressure = std::max(0.2f, event.tfinger.pressure);
                slot->age = 0.0f;
                slot->pulse = 1.0f;
            }
            break;
        }

        case SDL_EVENT_FINGER_MOTION: {
            if (TouchPoint* slot = findById(event.tfinger.fingerID)) {
                slot->x = std::clamp(event.tfinger.x, 0.0f, 1.0f);
                slot->y = std::clamp(event.tfinger.y, 0.0f, 1.0f);
                slot->pressure = std::max(0.2f, event.tfinger.pressure);
                slot->pulse = std::min(1.0f, slot->pulse + 0.15f);
            }
            break;
        }

        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: {
            if (TouchPoint* slot = findById(event.tfinger.fingerID)) {
                slot->active = false;
                slot->pulse = 0.0f;
            }
            break;
        }

        // Desktop / mouse fallback so the same code behaves cleanly with a pointer
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            if (event.button.which != SDL_TOUCH_MOUSEID) {
                mouseDown_ = true;
                TouchPoint* slot = findById(kMouseFingerId);
                if (!slot) slot = findFreeSlot();
                if (slot) {
                    slot->active = true;
                    slot->id = kMouseFingerId;
                    slot->x = std::clamp(event.button.x / static_cast<float>(viewW_), 0.0f, 1.0f);
                    slot->y = std::clamp(event.button.y / static_cast<float>(viewH_), 0.0f, 1.0f);
                    slot->pressure = 1.0f;
                    slot->age = 0.0f;
                    slot->pulse = 1.0f;
                }
            }
            break;
        }

        case SDL_EVENT_MOUSE_MOTION: {
            if (mouseDown_ && event.motion.which != SDL_TOUCH_MOUSEID) {
                if (TouchPoint* slot = findById(kMouseFingerId)) {
                    slot->x = std::clamp(event.motion.x / static_cast<float>(viewW_), 0.0f, 1.0f);
                    slot->y = std::clamp(event.motion.y / static_cast<float>(viewH_), 0.0f, 1.0f);
                }
            }
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_UP: {
            if (event.button.which != SDL_TOUCH_MOUSEID) {
                mouseDown_ = false;
                if (TouchPoint* slot = findById(kMouseFingerId)) {
                    slot->active = false;
                }
            }
            break;
        }

        default:
            break;
    }
}

void InputState::update(float dt) {
    for (auto& pt : points_) {
        if (pt.active) {
            pt.age += dt;
            pt.pulse = std::max(0.0f, pt.pulse - dt * 2.2f);
        }
    }
}

int InputState::activeCount() const noexcept {
    int count = 0;
    for (const auto& pt : points_) {
        if (pt.active) ++count;
    }
    return count;
}

} // namespace sdl_demo
