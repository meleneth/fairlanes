#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>
#include "battlefield_vert.hpp"
#include "battlefield_frag.hpp"
#include "widgets.hpp"

namespace fl::mobile {
// Temporary world geometry, independent of gameplay and simulation RNG.
class BattlefieldScene {
  struct Vertex { float x,y,z,r,g,b; };
  using Point = std::array<float,3>;
  SDL_GPUDevice* device_{};
  SDL_GPUGraphicsPipeline* pipeline_{};
  SDL_GPUBuffer* vertices_{};
  SDL_Texture* image_{};
  SDL_GPUTexture* depth_{};
  Uint32 count_{};
  int w_{}, h_{};
  std::string error_;
  static constexpr auto color_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
  static constexpr auto depth_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
  static std::vector<Vertex> geometry() {
    std::vector<Vertex> out;
    const auto quad = [&](Point a, Point b, Point c, Point d, Point tint) {
      for (const auto& p : {a,b,c,a,c,d})
        out.push_back({p[0],p[1],p[2],tint[0],tint[1],tint[2]});
    };
    const auto box = [&](float x,float y,float z,float sx,float sy,float sz,Point tint) {
      const float l=x-sx/2, r=x+sx/2, b=y, t=y+sy, n=z-sz/2, f=z+sz/2;
      const Point dark{tint[0]*0.65F,tint[1]*0.65F,tint[2]*0.65F};
      quad({l,b,n},{r,b,n},{r,t,n},{l,t,n},tint);
      quad({r,b,f},{l,b,f},{l,t,f},{r,t,f},dark);
      quad({l,b,f},{l,b,n},{l,t,n},{l,t,f},dark);
      quad({r,b,n},{r,b,f},{r,t,f},{r,t,n},dark);
      quad({l,t,n},{r,t,n},{r,t,f},{l,t,f},tint);
      quad({l,b,f},{r,b,f},{r,b,n},{l,b,n},dark);
    };
    quad({-7,0,-7},{7,0,-7},{7,0,7},{-7,0,7},{0.24F,0.39F,0.22F});
    for (int i=-1;i<=1;++i) {
      const float x=static_cast<float>(i)*2.1F;
      for (float z : {-4.5F,-2.4F,2.4F,4.5F}) {
        const Point color=z<0 ? Point{0.26F,0.53F,0.81F} : Point{0.75F,0.32F,0.24F};
        box(x,0.015F,z,1.65F,0.08F,1.65F,color);
      }
    }
    // Fixture characters; modular geometric parts, not final art.
    for (float side : {-1.0F,1.0F}) {
      const Point armor=side<0 ? Point{0.25F,0.48F,0.78F}:Point{0.67F,0.26F,0.19F};
      const float z=side*2.4F;
      box(0,0.1F,z,0.9F,0.85F,0.6F,armor);
      box(0,0.95F,z,1.1F,0.95F,0.9F,{0.73F,0.55F,0.38F});
      box(0,1.8F,z,1.18F,0.23F,0.95F,armor);
      box(-0.65F,0.4F,z,0.35F,0.7F,0.35F,armor);
      box(0.65F,0.4F,z,0.35F,0.7F,0.35F,armor);
      box(0.8F,0.35F,z,0.15F,1.5F,0.18F,{0.8F,0.83F,0.86F});
    }
    for (float x : {-5.5F,5.5F}) for (float z : {-4.0F,0.0F,4.0F}) {
      box(x,0,z,0.5F,2.3F,0.5F,{0.34F,0.22F,0.12F});
      box(x,1.4F,z,1.8F,2.0F,1.8F,{0.19F,0.39F,0.16F});
    }
    return out;
  }
  bool fail(const char* stage) {
    error_=std::string(stage)+": "+SDL_GetError();
    SDL_Log("Battlefield %s",error_.c_str());
    return false;
  }
  SDL_GPUShader* shader(const unsigned char* bytes,std::size_t size,SDL_GPUShaderStage stage) const {
    SDL_GPUShaderCreateInfo info{};
    info.code=bytes; info.code_size=size; info.entrypoint="main";
    info.format=SDL_GPU_SHADERFORMAT_SPIRV; info.stage=stage;
    info.num_uniform_buffers=stage==SDL_GPU_SHADERSTAGE_VERTEX ? 1U : 0U;
    return SDL_CreateGPUShader(device_,&info);
  }
  bool initialize(SDL_Renderer* renderer) {
    device_=SDL_GetGPURendererDevice(renderer);
    if (!device_) return fail("No GPU renderer");
    auto* vs=shader(battlefield_vert,sizeof(battlefield_vert),SDL_GPU_SHADERSTAGE_VERTEX);
    if (!vs) return fail("Vertex shader");
    auto* fs=shader(battlefield_frag,sizeof(battlefield_frag),SDL_GPU_SHADERSTAGE_FRAGMENT);
    if (!fs) { SDL_ReleaseGPUShader(device_,vs); return fail("Fragment shader"); }
    const SDL_GPUVertexBufferDescription buffer{0,sizeof(Vertex),SDL_GPU_VERTEXINPUTRATE_VERTEX,0};
    const std::array<SDL_GPUVertexAttribute,2> attributes{{
      {0,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,0},
      {1,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,r)}
    }};
    SDL_GPUColorTargetDescription target{}; target.format=color_format;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader=vs; info.fragment_shader=fs;
    info.vertex_input_state={&buffer,1,attributes.data(),2};
    info.primitive_type=SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode=SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode=SDL_GPU_CULLMODE_NONE;
    info.multisample_state.sample_count=SDL_GPU_SAMPLECOUNT_1;
    info.depth_stencil_state.enable_depth_test=true;
    info.depth_stencil_state.enable_depth_write=true;
    info.depth_stencil_state.compare_op=SDL_GPU_COMPAREOP_LESS;
    info.target_info.color_target_descriptions=&target;
    info.target_info.num_color_targets=1;
    info.target_info.depth_stencil_format=depth_format;
    info.target_info.has_depth_stencil_target=true;
    pipeline_=SDL_CreateGPUGraphicsPipeline(device_,&info);
    SDL_ReleaseGPUShader(device_,vs); SDL_ReleaseGPUShader(device_,fs);
    if (!pipeline_) return fail("Pipeline");
    const auto mesh=geometry();
    count_=static_cast<Uint32>(mesh.size());
    const auto bytes=static_cast<Uint32>(mesh.size()*sizeof(Vertex));
    SDL_GPUBufferCreateInfo bi{}; bi.usage=SDL_GPU_BUFFERUSAGE_VERTEX; bi.size=bytes;
    vertices_=SDL_CreateGPUBuffer(device_,&bi);
    if (!vertices_) return fail("Vertex buffer");
    SDL_GPUTransferBufferCreateInfo ti{}; ti.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD; ti.size=bytes;
    auto* upload=SDL_CreateGPUTransferBuffer(device_,&ti);
    if (!upload) return fail("Upload buffer");
    auto* mapped=SDL_MapGPUTransferBuffer(device_,upload,false);
    if (!mapped) { SDL_ReleaseGPUTransferBuffer(device_,upload); return fail("Map"); }
    std::memcpy(mapped,mesh.data(),bytes);
    SDL_UnmapGPUTransferBuffer(device_,upload);
    auto* commands=SDL_AcquireGPUCommandBuffer(device_);
    if (!commands) { SDL_ReleaseGPUTransferBuffer(device_,upload); return fail("Upload command"); }
    auto* copy=SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTransferBufferLocation from{upload,0};
    const SDL_GPUBufferRegion to{vertices_,0,bytes};
    SDL_UploadToGPUBuffer(copy,&from,&to,false);
    SDL_EndGPUCopyPass(copy);
    const bool submitted=SDL_SubmitGPUCommandBuffer(commands);
    SDL_ReleaseGPUTransferBuffer(device_,upload);
    return submitted || fail("Upload submit");
  }
  bool resize(SDL_Renderer* renderer,int w,int h) {
    if (image_ && depth_ && w==w_ && h==h_) return true;
    if (image_) { SDL_DestroyTexture(image_); image_=nullptr; }
    if (depth_) { SDL_ReleaseGPUTexture(device_,depth_); depth_=nullptr; }
    w_=w; h_=h;
    image_=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,w,h);
    if (!image_) return fail("Color texture");
    SDL_GPUTextureCreateInfo info{};
    info.type=SDL_GPU_TEXTURETYPE_2D; info.format=depth_format;
    info.usage=SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    info.width=static_cast<Uint32>(w); info.height=static_cast<Uint32>(h);
    info.layer_count_or_depth=1; info.num_levels=1; info.sample_count=SDL_GPU_SAMPLECOUNT_1;
    depth_=SDL_CreateGPUTexture(device_,&info);
    return depth_ || fail("Depth texture");
  }
public:
  BattlefieldScene()=default;
  BattlefieldScene(const BattlefieldScene&)=delete;
  BattlefieldScene& operator=(const BattlefieldScene&)=delete;
  ~BattlefieldScene() {
    if (image_) SDL_DestroyTexture(image_);
    if (depth_) SDL_ReleaseGPUTexture(device_,depth_);
    if (vertices_) SDL_ReleaseGPUBuffer(device_,vertices_);
    if (pipeline_) SDL_ReleaseGPUGraphicsPipeline(device_,pipeline_);
  }
  bool draw(SDL_Renderer* renderer,Rect bounds) {
    if (!error_.empty()) return false;
    if (!device_ && !initialize(renderer)) return false;
    if (bounds.w<1 || bounds.h<1) return false;
    float sx=1,sy=1;
    SDL_GetRenderScale(renderer,&sx,&sy);
    const int w=std::clamp(static_cast<int>(bounds.w*sx),1,2048);
    const int h=std::clamp(static_cast<int>(bounds.h*sy),1,2048);
    if (!resize(renderer,w,h)) return false;
    auto* color=static_cast<SDL_GPUTexture*>(SDL_GetPointerProperty(
      SDL_GetTextureProperties(image_),SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER,nullptr));
    if (!color) return fail("GPU texture handle");
    if (!SDL_FlushRenderer(renderer)) return fail("Flush");
    auto* commands=SDL_AcquireGPUCommandBuffer(device_);
    if (!commands) return fail("Frame command");
    SDL_GPUColorTargetInfo ct{};
    ct.texture=color; ct.clear_color={0.10F,0.17F,0.15F,1.0F};
    ct.load_op=SDL_GPU_LOADOP_CLEAR; ct.store_op=SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo dt{};
    dt.texture=depth_; dt.clear_depth=1.0F;
    dt.load_op=SDL_GPU_LOADOP_CLEAR; dt.store_op=SDL_GPU_STOREOP_DONT_CARE;
    dt.stencil_load_op=SDL_GPU_LOADOP_DONT_CARE; dt.stencil_store_op=SDL_GPU_STOREOP_DONT_CARE;
    const float aspect=static_cast<float>(w)/static_cast<float>(h);
    const float scale=0.125F;
    const std::array<float,4> camera{scale/std::max(1.0F,aspect),scale*std::min(1.0F,aspect),0,0};
    SDL_PushGPUVertexUniformData(commands,0,camera.data(),sizeof(camera));
    auto* pass=SDL_BeginGPURenderPass(commands,&ct,1,&dt);
    SDL_BindGPUGraphicsPipeline(pass,pipeline_);
    const SDL_GPUBufferBinding binding{vertices_,0};
    SDL_BindGPUVertexBuffers(pass,0,&binding,1);
    SDL_DrawGPUPrimitives(pass,count_,1,0,0);
    SDL_EndGPURenderPass(pass);
    if (!SDL_SubmitGPUCommandBuffer(commands)) return fail("Frame submit");
    const SDL_FRect dest{bounds.x,bounds.y,bounds.w,bounds.h};
    return SDL_RenderTexture(renderer,image_,nullptr,&dest) || fail("Composite");
  }
  const std::string& error() const { return error_; }
};
} // namespace fl::mobile
