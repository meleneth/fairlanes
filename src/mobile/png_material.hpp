#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <cstring>
#include <cstddef>

namespace fl::mobile {
// PNG source bytes are embedded at build time, so desktop and APK use the
// identical decoder and don't depend on working-directory or asset paths.
inline SDL_GPUTexture* upload_png(SDL_GPUDevice* device, const unsigned char* bytes, std::size_t size) {
  auto* io=SDL_IOFromConstMem(bytes,size);
  if (!io) return nullptr;
  auto* source=SDL_LoadPNG_IO(io,true);
  if (!source) return nullptr;
  auto* rgba=SDL_ConvertSurface(source,SDL_PIXELFORMAT_RGBA32);
  SDL_DestroySurface(source);
  if (!rgba) return nullptr;
  const auto w=static_cast<Uint32>(rgba->w);
  const auto h=static_cast<Uint32>(rgba->h);
  const Uint32 row=w*4U;
  SDL_GPUTextureCreateInfo tex{};
  tex.type=SDL_GPU_TEXTURETYPE_2D; tex.format=SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
  tex.usage=SDL_GPU_TEXTUREUSAGE_SAMPLER; tex.width=w; tex.height=h;
  tex.layer_count_or_depth=1; tex.num_levels=1; tex.sample_count=SDL_GPU_SAMPLECOUNT_1;
  auto* texture=SDL_CreateGPUTexture(device,&tex);
  SDL_GPUTransferBufferCreateInfo info{};
  info.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD; info.size=row*h;
  auto* transfer=texture ? SDL_CreateGPUTransferBuffer(device,&info) : nullptr;
  auto* mapped=transfer ? static_cast<unsigned char*>(SDL_MapGPUTransferBuffer(device,transfer,false)) : nullptr;
  bool submitted=false;
  if (mapped) {
    const auto* pixels=static_cast<const unsigned char*>(rgba->pixels);
    for (Uint32 y=0;y<h;++y)
      std::memcpy(mapped+static_cast<std::size_t>(y)*row,
                  pixels+static_cast<std::size_t>(y)*static_cast<std::size_t>(rgba->pitch),row);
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
  SDL_DestroySurface(rgba);
  if (transfer) SDL_ReleaseGPUTransferBuffer(device,transfer);
  if (!submitted && texture) { SDL_ReleaseGPUTexture(device,texture); texture=nullptr; }
  return texture;
}
} // namespace fl::mobile
