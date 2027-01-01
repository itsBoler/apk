#include "renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace sdl_demo {

namespace {
struct alignas(16) TouchUniform {
    float resolution[2];
    float time;
    float activeCount;
    // vec4 array: (x, y, pulse, activeFlag)
    float points[InputState::kMaxPoints][4];
};
} // namespace

bool Renderer::init(SDL_Window* window) {
    window_ = window;

    // Request SPIR-V (Vulkan on Android API 26+)
    device_ = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, nullptr);
    if (!device_) {
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "SDL_CreateGPUDevice failed: %s", SDL_GetError());
        return false;
    }

    driverName_ = SDL_GetGPUDeviceDriver(device_);
    if (!SDL_ClaimWindowForGPUDevice(device_, window_)) {
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "SDL_ClaimWindowForGPUDevice failed: %s", SDL_GetError());
        SDL_DestroyGPUDevice(device_);
        device_ = nullptr;
        return false;
    }

    SDL_SetGPUSwapchainParameters(device_,
                                  window_,
                                  SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                  SDL_GPU_PRESENTMODE_VSYNC);

    if (!tryLoadPipeline()) {
        SDL_LogWarn(SDL_LOG_CATEGORY_GPU,
                    "SPIR-V shaders not found in assets/shaders/. Using clear/scissor SDL_GPU fallback.");
    }

    return true;
}

SDL_GPUShader* Renderer::loadSpirvShader(const char* relativePath,
                                         SDL_GPUShaderStage stage,
                                         Uint32 numUniformBuffers) {
    std::string fullPath = relativePath;
    if (const char* projectDir = std::getenv("ACODE_PROJECT_DIR"); projectDir && projectDir[0] != '\0') {
        fullPath = std::string(projectDir) + "/" + relativePath;
    }

    size_t codeSize = 0;
    void* code = SDL_LoadFile(fullPath.c_str(), &codeSize);
    if (!code) {
        code = SDL_LoadFile(relativePath, &codeSize);
    }
    if (!code || codeSize == 0) {
        if (code) SDL_free(code);
        return nullptr;
    }

    SDL_GPUShaderCreateInfo info{};
    info.code = static_cast<const Uint8*>(code);
    info.code_size = codeSize;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;
    info.num_samplers = 0;
    info.num_storage_textures = 0;
    info.num_storage_buffers = 0;
    info.num_uniform_buffers = numUniformBuffers;

    SDL_GPUShader* shader = SDL_CreateGPUShader(device_, &info);
    SDL_free(code);
    if (!shader) {
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "SDL_CreateGPUShader(%s) failed: %s",
                     relativePath, SDL_GetError());
    }
    return shader;
}

bool Renderer::tryLoadPipeline() {
    SDL_GPUShader* vert = loadSpirvShader("assets/shaders/quad.vert.spv",
                                          SDL_GPU_SHADERSTAGE_VERTEX, 0);
    SDL_GPUShader* frag = loadSpirvShader("assets/shaders/quad.frag.spv",
                                          SDL_GPU_SHADERSTAGE_FRAGMENT, 1);
    if (!vert || !frag) {
        if (vert) SDL_ReleaseGPUShader(device_, vert);
        if (frag) SDL_ReleaseGPUShader(device_, frag);
        return false;
    }

    SDL_GPUColorTargetDescription colorDesc{};
    colorDesc.format = SDL_GetGPUSwapchainTextureFormat(device_, window_);

    SDL_GPUGraphicsPipelineCreateInfo pinfo{};
    pinfo.vertex_shader = vert;
    pinfo.fragment_shader = frag;
    pinfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pinfo.target_info.color_target_descriptions = &colorDesc;
    pinfo.target_info.num_color_targets = 1;

    pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pinfo);

    SDL_ReleaseGPUShader(device_, vert);
    SDL_ReleaseGPUShader(device_, frag);

    if (!pipeline_) {
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "SDL_CreateGPUGraphicsPipeline failed: %s", SDL_GetError());
        return false;
    }
    return true;
}

void Renderer::render(const InputState& input, float dt) {
    if (!device_ || !window_) return;
    time_ += dt;

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    if (!cmd) return;

    SDL_GPUTexture* swapchain = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window_, &swapchain, &width, &height)) {
        SDL_CancelGPUCommandBuffer(cmd);
        return;
    }
    if (!swapchain || width == 0 || height == 0) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return;
    }

    SDL_GPUColorTargetInfo colorTarget{};
    colorTarget.texture = swapchain;
    colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTarget.store_op = SDL_GPU_STOREOP_STORE;
    colorTarget.clear_color = {0.045f, 0.065f, 0.105f, 1.0f};

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &colorTarget, 1, nullptr);

    if (pipeline_) {
        TouchUniform u{};
        u.resolution[0] = static_cast<float>(width);
        u.resolution[1] = static_cast<float>(height);
        u.time = time_;
        u.activeCount = static_cast<float>(input.activeCount());

        const auto& pts = input.points();
        for (std::size_t i = 0; i < InputState::kMaxPoints; ++i) {
            u.points[i][0] = pts[i].x;
            u.points[i][1] = pts[i].y;
            u.points[i][2] = pts[i].pulse;
            u.points[i][3] = pts[i].active ? 1.0f : 0.0f;
        }

        SDL_BindGPUGraphicsPipeline(pass, pipeline_);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof(u));
        // Fullscreen triangle generated in vertex shader via gl_VertexIndex
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    } else {
        SDL_EndGPURenderPass(pass);

        // Fallback when shaders have not been compiled to SPIR-V yet:
        // render responsive multitouch rectangles using pure SDL_GPU scissor passes.
        const auto& pts = input.points();
        for (std::size_t i = 0; i < InputState::kMaxPoints; ++i) {
            if (!pts[i].active) continue;
            SDL_GPUColorTargetInfo touchTarget{};
            touchTarget.texture = swapchain;
            touchTarget.load_op = SDL_GPU_LOADOP_LOAD;
            touchTarget.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* tpass = SDL_BeginGPURenderPass(cmd, &touchTarget, 1, nullptr);
            const int box = static_cast<int>(std::min(width, height) * (0.14f + pts[i].pulse * 0.06f));
            SDL_Rect sc{};
            sc.x = std::clamp(static_cast<int>(pts[i].x * width) - box / 2, 0, static_cast<int>(width) - 1);
            sc.y = std::clamp(static_cast<int>(pts[i].y * height) - box / 2, 0, static_cast<int>(height) - 1);
            sc.w = std::min(box, static_cast<int>(width) - sc.x);
            sc.h = std::min(box, static_cast<int>(height) - sc.y);
            SDL_SetGPUScissor(tpass, &sc);
            SDL_EndGPURenderPass(tpass);
        }
    }

    SDL_SubmitGPUCommandBuffer(cmd);
}

void Renderer::shutdown() {
    if (device_) {
        if (pipeline_) {
            SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
            pipeline_ = nullptr;
        }
        SDL_ReleaseWindowFromGPUDevice(device_, window_);
        SDL_DestroyGPUDevice(device_);
        device_ = nullptr;
    }
}

} // namespace sdl_demo
