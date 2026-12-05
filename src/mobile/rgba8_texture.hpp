#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <cstddef>
#include <cstring>
#include <limits>

namespace fl::mobile {
inline SDL_GPUTexture* upload_rgba8(SDL_GPUDevice* device, const unsigned char* bytes, std::size_t size) {
  // The cooker writes two little-endian dimensions before the RGBA8 rows.
  Uint32 dimensions[2];
  if (size < sizeof(dimensions)) {
    SDL_SetError("Truncated RGBA8 texture header");
    return nullptr;
  }
  std::memcpy(dimensions, bytes, sizeof(dimensions));
  const Uint32 w=SDL_Swap32LE(dimensions[0]);
  const Uint32 h=SDL_Swap32LE(dimensions[1]);
  const std::size_t pixel_bytes=size-sizeof(dimensions);
  if (w == 0 || h == 0 || pixel_bytes > std::numeric_limits<Uint32>::max() ||
      pixel_bytes % 4 != 0 || pixel_bytes / 4 != static_cast<Uint64>(w) * h) {
    SDL_SetError("Invalid RGBA8 texture dimensions or payload size");
    return nullptr;
  }
  SDL_GPUTextureCreateInfo tex{};
  tex.type=SDL_GPU_TEXTURETYPE_2D; tex.format=SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
  tex.usage=SDL_GPU_TEXTUREUSAGE_SAMPLER; tex.width=w; tex.height=h;
  tex.layer_count_or_depth=1; tex.num_levels=1; tex.sample_count=SDL_GPU_SAMPLECOUNT_1;
  auto* texture=SDL_CreateGPUTexture(device,&tex);
  SDL_GPUTransferBufferCreateInfo info{};
  info.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD; info.size=static_cast<Uint32>(pixel_bytes);
  auto* transfer=texture ? SDL_CreateGPUTransferBuffer(device,&info) : nullptr;
  auto* mapped=transfer ? static_cast<unsigned char*>(SDL_MapGPUTransferBuffer(device,transfer,false)) : nullptr;
  bool submitted=false;
  if (mapped) {
    std::memcpy(mapped, bytes+sizeof(dimensions), pixel_bytes);
    SDL_UnmapGPUTransferBuffer(device,transfer);
    if (auto* commands=SDL_AcquireGPUCommandBuffer(device)) {
      if (auto* pass=SDL_BeginGPUCopyPass(commands)) {
        const SDL_GPUTextureTransferInfo from{transfer,0,w,h};
        const SDL_GPUTextureRegion to{texture,0,0,0,0,0,w,h,1};
        SDL_UploadToGPUTexture(pass,&from,&to,false);
        SDL_EndGPUCopyPass(pass);
        submitted=SDL_SubmitGPUCommandBuffer(commands);
      } else SDL_CancelGPUCommandBuffer(commands);
    }
  }
  if (transfer) SDL_ReleaseGPUTransferBuffer(device,transfer);
  if (!submitted && texture) { SDL_ReleaseGPUTexture(device,texture); texture=nullptr; }
  return texture;
}
} // namespace fl::mobile
