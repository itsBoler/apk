#pragma once

#include "input.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>

namespace sdl_demo {

class Renderer {
public:
    bool init(SDL_Window* window);
    void shutdown();
    void render(const InputState& input, float dt);

    [[nodiscard]] const char* driverName() const noexcept { return driverName_; }

private:
    bool tryLoadPipeline();
    SDL_GPUShader* loadSpirvShader(const char* relativePath,
                                   SDL_GPUShaderStage stage,
                                   Uint32 numUniformBuffers);

    SDL_Window* window_ = nullptr;
    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUGraphicsPipeline* pipeline_ = nullptr;
    const char* driverName_ = "none";
    float time_ = 0.0f;
};

} // namespace sdl_demo
