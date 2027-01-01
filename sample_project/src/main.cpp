#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "audio.hpp"
#include "input.hpp"
#include "renderer.hpp"

#include <algorithm>
#include <cstdint>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_WindowFlags winFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    SDL_Window* window = SDL_CreateWindow("SDL3 + SDL_GPU Multitouch Synth", 1280, 720, winFlags);
    if (!window) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    sdl_demo::Renderer renderer;
    if (!renderer.init(window)) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "SDL_GPU init failed");
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    sdl_demo::AudioSynth audio;
    const bool audioReady = audio.init();
    if (!audioReady) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "Audio unavailable, continuing silently");
    }

    sdl_demo::InputState input;
    bool running = true;
    bool paused = false;
    uint64_t lastTicks = SDL_GetTicksNS();

    SDL_Log("AcodeSDL3 sample started (GPU driver: %s, Audio: %s)",
            renderer.driverName(),
            audioReady ? "active" : "disabled");

    while (running) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;

                case SDL_EVENT_WILL_ENTER_BACKGROUND:
                    paused = true;
                    audio.setPaused(true);
                    break;

                case SDL_EVENT_DID_ENTER_FOREGROUND:
                    paused = false;
                    audio.setPaused(false);
                    lastTicks = SDL_GetTicksNS();
                    break;

                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_AC_BACK || event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                    break;

                default:
                    input.handleEvent(event);
                    break;
            }
        }

        const uint64_t now = SDL_GetTicksNS();
        const float dt = std::clamp(static_cast<float>(now - lastTicks) / 1e9f, 0.0f, 0.1f);
        lastTicks = now;

        input.update(dt);

        if (!paused) {
            audio.updateFromTouches(input.points(), input.maxPoints());
            renderer.render(input, dt);
        } else {
            SDL_Delay(16);
        }
    }

    audio.shutdown();
    renderer.shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
