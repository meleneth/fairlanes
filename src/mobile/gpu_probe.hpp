#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <string>

namespace fl::mobile {
struct GpuProbeResult {
  std::string status;
  std::string detail;
};

// Startup only: the GPU owns the swapchain exclusively until this returns.
// The normal SDL renderer is created afterwards, including on probe failure.
inline GpuProbeResult probe_gpu(SDL_Window* window) {
  auto* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
  if (!device) return {"GPU: device failed", SDL_GetError()};
  GpuProbeResult result{"GPU: device ready", SDL_GetGPUDeviceDriver(device)};
  if (!SDL_ClaimWindowForGPUDevice(device, window)) {
    result = {"GPU: claim failed", SDL_GetError()};
    SDL_DestroyGPUDevice(device);
    return result;
  }
  auto* commands = SDL_AcquireGPUCommandBuffer(device);
  if (!commands) {
    result = {"GPU: command failed", SDL_GetError()};
  } else {
    SDL_GPUTexture* texture = nullptr;
    Uint32 w = 0, h = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &texture, &w, &h)) {
      result = {"GPU: acquire failed", SDL_GetError()};
      SDL_CancelGPUCommandBuffer(commands);
    } else if (!texture) {
      result = {"GPU: no drawable", "Swapchain unavailable at startup"};
      SDL_CancelGPUCommandBuffer(commands);
    } else {
      SDL_GPUColorTargetInfo target{};
      target.texture = texture;
      target.clear_color = {0.12F, 0.32F, 0.24F, 1.0F};
      target.load_op = SDL_GPU_LOADOP_CLEAR;
      target.store_op = SDL_GPU_STOREOP_STORE;
      auto* pass = SDL_BeginGPURenderPass(commands, &target, 1, nullptr);
      if (pass) {
        SDL_EndGPURenderPass(pass);
        if (SDL_SubmitGPUCommandBuffer(commands)) {
          if (SDL_WaitForGPUIdle(device)) {
            result = {"GPU: Vulkan clear OK", std::to_string(w) + "x" + std::to_string(h)};
          } else {
            result = {"GPU: idle failed", SDL_GetError()};
          }
        } else {
          result = {"GPU: submit failed", SDL_GetError()};
        }
      } else {
        result = {"GPU: pass failed", SDL_GetError()};
        // An acquired swapchain image must be submitted, not canceled.
        SDL_SubmitGPUCommandBuffer(commands);
      }
    }
  }
  SDL_ReleaseWindowFromGPUDevice(device, window);
  SDL_DestroyGPUDevice(device);
  return result;
}
} // namespace fl::mobile
