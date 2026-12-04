#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <cmath>
#include "png_material.hpp"
#include "battlefield_content.hpp"
#include "battlefield_atlas.hpp"
#include "battlefield_atlas_png.hpp"
#include "battlefield_camera.hpp"
#include "battlefield_roster.hpp"
#include "battlefield_decal_geometry.hpp"
#include "fl/presentation/decal_metadata.hpp"
#include <optional>
#include "ground_png.hpp"
#include "cloth_png.hpp"
#include "metal_png.hpp"
#include <string>
#include <vector>
#include "battlefield_vert.hpp"
#include "battlefield_frag.hpp"
#include "widgets.hpp"

namespace fl::mobile {
// Temporary world geometry, independent of gameplay and simulation RNG.
class BattlefieldScene {
  struct Vertex { float x,y,z,r,g,b,u,v,nx,ny,nz; };
  using Material = battlefield_content::Material;
  static constexpr std::size_t atlas_batch=3;
  static constexpr std::size_t material_count=4;
  // Generic art for hero accessories that have no dedicated map yet.
  static constexpr const battlefield_atlas::Region* hero_detail_texture(std::string_view id) {
    using battlefield_atlas::find;
    if(id.starts_with("hair_") || id=="beard") return find("characters/hair");
    if(id.ends_with("_gem") || id=="plate_crest" || id=="leather_buckle" || id=="robe_sash")
      return find("characters/accent");
    if(id=="leather_belt") return find("characters/leather");
    return find("characters/cloth");
  }
  static_assert([] {
    for(const auto key: {"characters/hair", "characters/accent", "characters/leather", "characters/cloth"})
      if(!battlefield_atlas::find(key)) return false;
    return true;
  }(), "Missing character source texture");
  static_assert([] {
    using K=fl::presentation::DecalAnimationKind;
    using Status=fl::ecs::components::CombatStatusKind;
    for(auto kind : fl::presentation::available_decal_animation_kinds()) {
      const auto key=battlefield_decal_texture(kind);
      if(kind==K::FlameWave || kind==K::HitpointNumber) {
        if(!key.empty()) return false;
      } else if(key.empty() || !battlefield_atlas::find(key)) {
        return false;
      }
    }
    const auto shield=battlefield_decal_texture(K::Aura,Status::Shield);
    const auto haste=battlefield_decal_texture(K::Projectile,Status::Haste);
    return shield=="effects/shield" && haste=="effects/haste" &&
      battlefield_atlas::find(shield) && battlefield_atlas::find(haste);
  }(), "Missing or unexpected battlefield effect texture");
  struct Batch { Uint32 first{}, count{}; };
  std::array<Batch,material_count> batches_{};
  std::array<SDL_GPUTexture*,material_count> materials_{};
  SDL_GPUSampler* sampler_{};
  using Point = std::array<float,3>;
  SDL_GPUDevice* device_{};
  SDL_GPUGraphicsPipeline* pipeline_{};
  SDL_GPUBuffer* vertices_{};
  SDL_GPUTransferBuffer* vertex_upload_{};
  Uint32 vertex_capacity_{};
  SDL_Texture* image_{};
  SDL_GPUTexture* depth_{};
  int w_{}, h_{};
  std::string error_;
  struct FloatingNumber { Point position; int amount; Color color; };
  std::vector<FloatingNumber> floating_numbers_;
  struct FloatingLabel { Point position; Color color; std::string text; };
  std::vector<FloatingLabel> level_labels_;
  struct ActorAnchor { entt::entity entity; Point position; bool hostile; };
  std::vector<ActorAnchor> actor_anchors_;
  struct HitRegion { entt::entity entity; Rect bounds; float depth; bool hostile; };
  std::vector<HitRegion> hit_regions_;
  std::optional<BattlefieldRoster> roster_;
  std::optional<std::size_t> gallery_index_;
  bool portrait_mode_{};
  float gallery_radius_{1.0F}, gallery_center_y_{}, gallery_angle_{};
  Point battlefield_low_{-7,0,-7}, battlefield_high_{7,4,7};
  static constexpr auto color_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
  static constexpr auto depth_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
  std::vector<Vertex> geometry(const BattlefieldRoster& roster,std::optional<std::size_t> gallery_index,float angle,bool portrait) {
    std::array<std::vector<Vertex>,material_count> groups;
    floating_numbers_.clear();
    level_labels_.clear();
    actor_anchors_.clear();
    const auto triangle = [&](Point a,Point b,Point c,Point tint,Material material,
                              std::array<float,2> uv_a,std::array<float,2> uv_b,std::array<float,2> uv_c) {
      const Point ab{b[0]-a[0],b[1]-a[1],b[2]-a[2]}, ac{c[0]-a[0],c[1]-a[1],c[2]-a[2]};
      Point n{ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0]};
      const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
      if (length<0.0001F) return;
      for (auto& component:n) component/=length;
      auto& out=groups[static_cast<std::size_t>(material)];
      const auto emit=[&](Point p,std::array<float,2> uv) {
        out.push_back({p[0],p[1],p[2],tint[0],tint[1],tint[2],uv[0],uv[1],n[0],n[1],n[2]});
      };
      emit(a,uv_a); emit(b,uv_b); emit(c,uv_c);
    };
    const auto quad=[&](Point a,Point b,Point c,Point d,Point tint,Material material,float repeat=1.0F) {
      triangle(a,b,c,tint,material,{0,0},{repeat,0},{repeat,repeat});
      triangle(a,c,d,tint,material,{0,0},{repeat,repeat},{0,repeat});
    };
    const auto box=[&](float x,float y,float z,float sx,float sy,float sz,Point tint,Material m) {
      const float l=x-sx/2,r=x+sx/2,b=y,t=y+sy,n=z-sz/2,f=z+sz/2;
      quad({r,b,n},{l,b,n},{l,t,n},{r,t,n},tint,m);
      quad({l,b,f},{r,b,f},{r,t,f},{l,t,f},tint,m);
      quad({l,b,n},{l,b,f},{l,t,f},{l,t,n},tint,m);
      quad({r,b,f},{r,b,n},{r,t,n},{r,t,f},tint,m);
      quad({l,t,f},{r,t,f},{r,t,n},{l,t,n},tint,m);
      quad({l,b,n},{r,b,n},{r,b,f},{l,b,f},tint,m);
    };
    const auto oval=[&](Point center,Point radii,Point tint,Material m) {
      constexpr int rings=12, segments=24;
      constexpr float pi=3.14159265F;
      const auto point=[&](float u,float v) {
        const float theta=u*2*pi, phi=v*pi;
        return Point{center[0]+radii[0]*std::sin(phi)*std::cos(theta),
          center[1]+radii[1]*std::cos(phi),center[2]+radii[2]*std::sin(phi)*std::sin(theta)};
      };
      for(int j=0;j<rings;++j) for(int i=0;i<segments;++i) {
        const float u=static_cast<float>(i)/segments,v=static_cast<float>(j)/rings;
        const float un=static_cast<float>(i+1)/segments,vn=static_cast<float>(j+1)/rings;
        const auto a=point(u,v),b=point(un,v),c=point(un,vn),d=point(u,vn);
        triangle(a,b,c,tint,m,{u,v},{un,v},{un,vn});
        triangle(a,c,d,tint,m,{u,v},{un,vn},{u,vn});
      }
    };
    const auto emit_part=[&](const battlefield_content::Part& part,float facing=1.0F) {
      const auto m=part.material;
      const auto& p=part.at;
      const auto& s=part.size;
      if(!part.mesh.empty()) {
        auto& out=groups[static_cast<std::size_t>(m)];
        for(const auto& v:part.mesh) {
          Point n{v.normal[0]/s[0]*facing,v.normal[1]/s[1],v.normal[2]/s[2]*facing};
          const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
          for(auto& component:n) component/=length;
          out.push_back({p[0]+v.position[0]*s[0]*facing,p[1]+v.position[1]*s[1],
            p[2]+v.position[2]*s[2]*facing,part.tint[0],part.tint[1],part.tint[2],
            v.uv[0],v.uv[1],n[0],n[1],n[2]});
        }
        return;
      }
      switch(part.shape) {
      case battlefield_content::Shape::Box:
        box(p[0],p[1],p[2],s[0],s[1],s[2],part.tint,m); break;
      case battlefield_content::Shape::Oval:
        oval(p,s,part.tint,m); break;
      case battlefield_content::Shape::Plane: {
        const float l=p[0]-s[0]/2,r=p[0]+s[0]/2,n=p[2]-s[2]/2,f=p[2]+s[2]/2;
        quad({l,p[1],f},{r,p[1],f},{r,p[1],n},{l,p[1],n},part.tint,m,part.repeat); break;
      }
      }
    };
    // The fragment shader uses separate UV domains for model paint and effect alpha.
    constexpr float model_uv_domain=10.0F, effect_uv_domain=20.0F;
    const auto move_to_atlas=[&](std::vector<Vertex>& source,std::size_t first,
                                 const battlefield_atlas::Region& region,float domain) {
      auto& destination=groups[atlas_batch];
      for(std::size_t i=first;i<source.size();++i) {
        auto vertex=source[i];
        vertex.u=domain+region.u0+(region.u1-region.u0)*std::clamp(vertex.u,0.0F,1.0F);
        vertex.v=region.v0+(region.v1-region.v0)*std::clamp(vertex.v,0.0F,1.0F);
        destination.push_back(vertex);
      }
      source.resize(first);
    };
    const auto emit_textured_part=[&](const battlefield_content::Part& part,
                                      float facing,const battlefield_atlas::Region* region) {
      auto& source=groups[static_cast<std::size_t>(part.material)];
      const auto first=source.size();
      emit_part(part,facing);
      if(region) move_to_atlas(source,first,*region,model_uv_domain);
    };
    if(gallery_index) {
      const auto parts=*gallery_index<battlefield_content::gallery.size() ?
        battlefield_content::monster_parts(battlefield_content::gallery[*gallery_index].kind) :
        std::span<const battlefield_content::Part>{battlefield_content::scarecrow};
      for(const auto& part:parts) emit_textured_part(part,1.0F,battlefield_atlas::find(part.texture));
    } else {
    const auto found=std::find_if(battlefield_content::arenas.begin(),battlefield_content::arenas.end(),
      [&](const auto& candidate) { return candidate.id==roster.arena_id; });
    const auto& arena=found==battlefield_content::arenas.end() ? battlefield_content::arenas.front() : *found;
    if (!portrait) {
    const auto id=arena.id;
    Point horizon{0.48F,0.64F,0.57F}, zenith{0.16F,0.32F,0.48F}, distant{0.22F,0.36F,0.27F};
    Point soil{0.40F,0.52F,0.28F};
    if(id.starts_with("plains")) {
      horizon={0.76F,0.79F,0.65F}; zenith={0.28F,0.52F,0.72F};
      distant={0.48F,0.55F,0.30F}; soil={0.63F,0.59F,0.32F};
    } else if(id.starts_with("swamp")) {
      horizon={0.40F,0.49F,0.37F}; zenith={0.11F,0.20F,0.19F};
      distant={0.18F,0.29F,0.24F}; soil={0.29F,0.36F,0.22F};
    } else if(id.starts_with("caves")) {
      horizon={0.20F,0.23F,0.31F}; zenith={0.065F,0.075F,0.12F};
      distant={0.13F,0.16F,0.23F}; soil={0.36F,0.35F,0.43F};
    } else if(id.starts_with("desert")) {
      horizon={0.91F,0.70F,0.45F}; zenith={0.36F,0.55F,0.70F};
      distant={0.65F,0.39F,0.24F}; soil={0.78F,0.59F,0.34F};
    }
    // Distant world-space backdrop. No simulation state or animated bounds.
    const auto backdrop_triangle=[&](Point a,Point b,Point c,Point ca,Point cb,Point cc) {
      auto& out=groups[static_cast<std::size_t>(Material::Ground)];
      const auto emit=[&](Point p,Point color) {
        out.push_back({p[0],p[1],p[2],color[0],color[1],color[2],2000,0,0,1,0});
      };
      emit(a,ca); emit(b,cb); emit(c,cc);
    };
    const auto backdrop_quad=[&](Point a,Point b,Point c,Point d,Point bottom,Point top) {
      backdrop_triangle(a,b,c,bottom,bottom,top);
      backdrop_triangle(a,c,d,bottom,top,top);
    };
    backdrop_quad({-100,-40,52},{100,-40,52},{100,0,52},{-100,0,52},horizon,horizon);
    backdrop_quad({-100,0,52},{100,0,52},{100,65,52},{-100,65,52},horizon,zenith);
    // Stable arena-specific silhouettes: no gameplay RNG and no shared hill profile.
    unsigned backdrop_seed=0;
    for(const char ch:id) backdrop_seed=backdrop_seed*31U+static_cast<unsigned char>(ch);
    const float shift=static_cast<float>(backdrop_seed%997U)*0.071F;
    const bool woodland=id.starts_with("woodland");
    const bool plains=id.starts_with("plains");
    const bool swamp=id.starts_with("swamp");
    const bool caves=id.starts_with("caves");
    const bool canyon=id=="desert_rocky_canyon";
    const bool temple=id=="desert_buried_temple";
    for(int layer=0;layer<3;++layer) {
      const float depth=44.0F-static_cast<float>(layer)*8.0F;
      const float band=static_cast<float>(layer);
      Point shade{};
      for(std::size_t axis=0;axis<3;++axis)
        shade[axis]=distant[axis]*(0.74F+0.13F*band)+horizon[axis]*(0.24F-0.12F*band);
      const auto profile=[&](float x) {
        const float p=x+shift+band*11.7F;
        const float slow=std::sin(p*0.095F);
        const float fast=std::sin(p*0.37F);
        if(woodland) return 2.5F+1.4F*slow+1.1F*fast;
        if(plains) return 0.7F+0.8F*slow+0.35F*std::sin(p*0.18F);
        if(swamp) return 0.4F+0.5F*slow+0.3F*fast;
        if(caves) return 3.2F+2.6F*std::abs(fast)+1.8F*slow;
        if(canyon) return 3.0F+3.7F*std::clamp(slow*2.5F,-0.4F,1.0F)+0.4F*fast;
        if(temple) return 1.2F+2.1F*std::max(0.0F,slow)+0.4F*fast;
        return 1.8F+1.6F*slow+0.8F*std::sin(p*0.17F+band);
      };
      const float step=canyon || caves ? 2.0F : 4.0F;
      for(int i=-50;i<50;++i) {
        const float x=static_cast<float>(i)*step;
        backdrop_quad({x,-18,depth},{x+step,-18,depth},
          {x+step,profile(x+step),depth},{x,profile(x),depth},shade,shade);
      }
      // Forest canopy and swamp snags break up the skyline, rather than
      // recoloring a mountain range. Keep these behind the authored props.
      if(woodland || swamp) {
        for(int i=-25;i<=25;++i) {
          const float n=static_cast<float>(i);
          const float p=n*2.37F+shift+band*9.0F;
          if(swamp && std::sin(p)<0.35F) continue;
          const float x=n*4.1F+0.9F*std::sin(p);
          const float base=profile(x)-0.5F;
          const float tall=woodland ? 2.1F+1.2F*std::abs(std::sin(p*1.7F))
            : 1.6F+2.0F*std::abs(std::sin(p*1.7F));
          const float silhouette_width=woodland ? 1.0F : 0.17F;
          backdrop_triangle({x-silhouette_width,base,depth-0.1F},{x+silhouette_width,base,depth-0.1F},
            {x+0.3F*std::sin(p),base+tall,depth-0.1F},shade,shade,shade);
          if(swamp) {
            backdrop_triangle({x,base+tall*0.5F,depth-0.1F},
              {x+0.15F,base+tall*0.68F,depth-0.1F},
              {x+0.95F*std::cos(p),base+tall*0.95F,depth-0.1F},shade,shade,shade);
          }
        }
      }
      // A cavern has an overhead rock silhouette instead of an open sky.
      if(caves) {
        for(int i=-35;i<35;++i) {
          const float x=static_cast<float>(i)*3.0F;
          const float p=x*0.31F+shift+band;
          const float bottom=10.5F+2.0F*std::sin(p);
          backdrop_quad({x,bottom,depth-0.2F},{x+3.0F,10.5F+2.0F*std::sin(p+0.93F),depth-0.2F},
            {x+3.0F,65,depth-0.2F},{x,65,depth-0.2F},shade,shade);
          if(std::cos(p)>0.1F)
            backdrop_triangle({x,bottom+0.4F,depth-0.3F},{x+1.7F,bottom+0.4F,depth-0.3F},
              {x+0.8F,bottom-1.5F-2.2F*std::abs(std::sin(p)),depth-0.3F},shade,shade,shade);
        }
      }
    }
    // Continuous ground fades into the distant silhouettes, instead of a
    // visibly bounded textured square. World-coordinate noise avoids tiling.
    const auto terrain=[&](Point a,Point b,Point c) {
      const auto uv=[](Point p) { return std::array<float,2>{1100+p[0],p[2]}; };
      triangle(a,b,c,soil,Material::Ground,uv(a),uv(b),uv(c));
    };
    terrain({-60,0,48},{60,0,48},{60,0,-60});
    terrain({-60,0,48},{60,0,-60},{-60,0,-60});
    for(const auto& part:arena.scenery) {
      if(part.id!="terrain") emit_textured_part(part,1.0F,
        part.texture.empty() ? nullptr : battlefield_atlas::find(part.texture));
    }
    // Frame the authored combat formation, not the surrounding scenery.
    // Reserve room for models, lunges and floating combat text.
    constexpr Point lower_margin{1.25F,0.1F,1.35F};
    constexpr Point upper_margin{1.25F,3.1F,1.35F};
    battlefield_low_=arena.heroes.front();
    battlefield_high_=battlefield_low_;
    for(const auto* formation : {&arena.heroes,&arena.enemies}) {
      for(const auto& anchor : *formation) {
        for(std::size_t axis=0;axis<3;++axis) {
          battlefield_low_[axis]=std::min(battlefield_low_[axis],anchor[axis]);
          battlefield_high_[axis]=std::max(battlefield_high_[axis],anchor[axis]);
        }
      }
    }
    for(std::size_t axis=0;axis<3;++axis) {
      battlefield_low_[axis]-=lower_margin[axis];
      battlefield_high_[axis]+=upper_margin[axis];
    }
    }
    const auto place=[&](const auto& side,bool hostile) {
      std::size_t slot=0;
      const auto& formation=hostile ? arena.enemies : arena.heroes;
      for(const auto& position:formation) {
        const Point anchor = portrait ? Point{} : position;
        if(slot>=side.size()) break;
        const auto member=side[slot++];
        if(member.entity==entt::null) continue;
        const Point effect_anchor{anchor[0],anchor[1],anchor[2]};
        std::size_t number_index=0;
        for(const auto& decal:member.visual.decals) {
          if(decal.kind==fl::presentation::DecalAnimationKind::HitpointNumber) {
            const auto c=decal.color;
            floating_numbers_.push_back({{effect_anchor[0]+0.18F*static_cast<float>(number_index++),
              effect_anchor[1]+1.6F+decal.progress*1.2F,effect_anchor[2]},decal.hitpoints,{c.red,c.green,c.blue}});
          } else {
            const auto key=battlefield_decal_texture(decal.kind,decal.status_kind);
            const auto* region=key.empty() ? nullptr : battlefield_atlas::find(key);
            auto& source=groups[static_cast<std::size_t>(Material::Metal)];
            sample_battlefield_decal(decal,effect_anchor,[&](Point pos,Point size,Point tint) {
              const auto first=source.size();
              box(pos[0],pos[1],pos[2],size[0],size[1],size[2],tint,Material::Metal);
              if(region) move_to_atlas(source,first,*region,effect_uv_domain);
            });
          }
        }
        const auto& pose=member.pose;
        if(!member.alive && pose.collapse>=1.0F) continue;
        if (!portrait)
          actor_anchors_.push_back({member.entity,
              {anchor[0], anchor[1] + pose.lift, anchor[2] + pose.forward * (hostile ? -1.0F : 1.0F)},
              hostile});
        const auto appearance=member.appearance;
        const auto& visual=member.visual;
        const float phase=angle*2.1F+static_cast<float>(slot)*2.39996F+(hostile ? 1.17F : 0.0F);
        const float idle=visual.frozen ? 0.0F : 0.010F*(1.0F+std::sin(phase));
        const float recoil=visual.hit ? 0.24F : 0.0F;
        if(visual.level_up) {
          const float progress=*visual.level_up;
          const float descent=1.0F-std::min(1.0F,progress*4.0F);
          level_labels_.push_back({{anchor[0],anchor[1]+2.65F+descent*descent*0.85F,anchor[2]},
            {255,224,82},"LEVEL UP!"});
          for(int i=0;i<16;++i) {
            const float p=static_cast<float>(i)/16.0F;
            const float a=p*6.2831853F+progress*14.0F;
            const float rise=std::fmod(p+progress*2.0F,1.0F);
            const float shimmer=0.035F+0.045F*std::abs(std::sin(a*3.0F));
            const float x=anchor[0]+0.78F*std::cos(a);
            const float z=anchor[2]+0.70F*std::sin(a);
            box(x,anchor[1]+0.15F+rise*2.5F,z,shimmer,shimmer*1.8F,shimmer,
              {1.0F,0.83F+0.17F*p,0.35F+0.65F*p},Material::Metal);
          }
        }
        if(member.alive) {
          // Persistent statuses are world-space effects, not floating labels.
          // Shield, haste and slow already have dedicated looping decals;
          // poison, dire bleed and freeze retain their existing geometry.
          using Status=fl::ecs::components::CombatStatusKind;
          std::array<bool,8> shown{};
          for(const auto& status:visual.statuses) {
            if(!status.kind) continue;
            const auto kind=*status.kind;
            const auto index=static_cast<std::size_t>(kind);
            if(index>=shown.size() || shown[index]) continue;
            shown[index]=true;
            constexpr float tau=6.2831853F;
            for(int i=0;i<6;++i) {
              const float p=static_cast<float>(i)/6.0F;
              const float a=p*tau+phase;
              const float cycle=std::fmod(p+angle*0.7F,1.0F);
              const float x=anchor[0]+0.83F*std::cos(a);
              const float z=anchor[2]+0.70F*std::sin(a);
              const float y=anchor[1];
              switch(kind) {
              case Status::Brace:
                box(x,y+0.08F,z,0.24F,0.30F,0.24F,{0.95F,0.72F,0.24F},Material::Metal);
                break;
              case Status::Blind:
                oval({x,y+1.45F+0.25F*cycle,z},{0.16F,0.12F,0.16F},
                     {0.28F,0.22F,0.38F},Material::Metal);
                break;
              case Status::Silence:
                if(i%2==0)
                  box(x,y+1.05F,z,0.16F,0.40F,0.16F,{0.76F,0.32F,0.96F},Material::Metal);
                break;
              case Status::Stun: {
                const float h=y+2.45F+0.12F*std::sin(a*2);
                const Point gold{1.0F,0.86F,0.25F};
                box(x,h,z,0.24F,0.06F,0.06F,gold,Material::Metal);
                box(x,h-0.09F,z,0.06F,0.24F,0.06F,gold,Material::Metal);
                break;
              }
              case Status::Burn: {
                const float h=y+0.12F+cycle*1.5F;
                const float radius=0.14F*(1.0F-cycle)+0.04F;
                const Point fire{1.0F,0.25F+0.5F*(1.0F-cycle),0.06F};
                triangle({x-radius,h,z},{x+radius,h,z},{x,h+0.45F,z},
                         fire,Material::Metal,{0,0},{1,0},{0.5F,1});
                triangle({x,h,z-radius},{x,h,z+radius},{x,h+0.45F,z},
                         fire,Material::Metal,{0,0},{1,0},{0.5F,1});
                break;
              }
              case Status::Shield:
              case Status::Haste:
              case Status::Slow:
                break;
              }
            }
          }
          const float time=static_cast<float>(roster.beat)*0.19F;
          for(int i=0;i<8;++i) {
            const float p=static_cast<float>(i)/8.0F;
            const float a=p*6.2831853F+time;
            const float cycle=std::fmod(p+time*0.23F,1.0F);
            const float x=anchor[0]+0.72F*std::cos(a);
            const float z=anchor[2]+0.60F*std::sin(a);
            if(visual.poisoned)
              oval({x,anchor[1]+0.25F+cycle*2.1F,z},{0.085F,0.11F,0.085F},{0.28F,1.0F,0.12F},Material::Metal);
            if(visual.bleeding)
              oval({x,anchor[1]+0.2F+(1.0F-cycle)*1.45F,z},{0.055F,0.13F,0.055F},{0.94F,0.035F,0.09F},Material::Metal);
            if(visual.frozen) {
              const float ice_height=0.95F+0.95F*p;
              const Point base{anchor[0]+1.25F*(x-anchor[0]),anchor[1]+0.08F,anchor[2]+1.25F*(z-anchor[2])};
              const Point tip{base[0],base[1]+ice_height,base[2]};
              constexpr Point ice{0.48F,0.85F,1.0F};
              const Point l{base[0]-0.22F,base[1],base[2]}, rr{base[0]+0.22F,base[1],base[2]};
              const Point n{base[0],base[1],base[2]-0.22F}, f{base[0],base[1],base[2]+0.22F};
              triangle(l,n,tip,ice,Material::Metal,{0,0},{1,0},{0.5F,1});
              triangle(n,rr,tip,ice,Material::Metal,{0,0},{1,0},{0.5F,1});
              triangle(rr,f,tip,ice,Material::Metal,{0,0},{1,0},{0.5F,1});
              triangle(f,l,tip,ice,Material::Metal,{0,0},{1,0},{0.5F,1});
            }
          }
        }

        // Local geometry only: casting, impacts and weapon motion use the same
        // authoritative presentation pose/clock as the actor.
        if(member.alive) {
          constexpr float tau=6.2831853F;
          if(visual.casting) {
            using A=fl::skills::SkillVisualArchetype;
            const auto archetype=*visual.casting;
            const bool magic=archetype==A::Aura || archetype==A::Burst ||
              archetype==A::Beam || archetype==A::Heal || archetype==A::Cleanse ||
              archetype==A::Glitch || archetype==A::Field;
            if(magic) {
              Point rune{0.47F,0.69F,1.0F};
              if(archetype==A::Heal || archetype==A::Cleanse) rune={0.38F,1,0.65F};
              if(archetype==A::Burst) rune={1,0.55F,0.19F};
              if(archetype==A::Glitch || archetype==A::Field) rune={0.83F,0.39F,1};
              for(int i=0;i<24;++i) {
                const float a=tau*static_cast<float>(i)/24.0F;
                const float radius=i%3==0 ? 0.82F : 0.94F;
                const float x=anchor[0]+radius*std::cos(a+phase*0.25F);
                const float z=anchor[2]+radius*std::sin(a+phase*0.25F);
                box(x,anchor[1]+0.025F,z,0.13F,0.035F,0.13F,rune,Material::Metal);
              }
            }
          }
          if(visual.hit) {
            const auto tint=visual.tint.value_or(fl::presentation::RgbColor{255,224,160});
            const Point rgb{tint.red/255.0F,tint.green/255.0F,tint.blue/255.0F};
            for(int i=0;i<10;++i) {
              const float a=tau*static_cast<float>(i)/10.0F;
              box(anchor[0]+0.83F*std::cos(a),anchor[1]+0.18F+0.08F*static_cast<float>(i%3),
                anchor[2]+0.75F*std::sin(a),0.09F,0.15F,0.09F,rgb,Material::Metal);
            }
          }
          if(!hostile && !visual.frozen && pose.swing>0.15F &&
             (appearance.mainhand==HandVisual::Blade || appearance.mainhand==HandVisual::Axe)) {
            constexpr Point bright{0.83F,0.94F,1};
            constexpr Point edge{0.31F,0.60F,0.94F};
            const float sweep=std::min(1.0F,pose.swing);
            for(int i=0;i<12;++i) {
              const float a=0.25F+2.0F*static_cast<float>(i)/12.0F;
              const float x=anchor[0]+0.9F*std::cos(a);
              const float z=anchor[2]+0.65F*std::sin(a)+pose.forward;
              box(x,anchor[1]+0.9F+0.38F*std::sin(a),z,
                0.08F+0.08F*sweep,0.04F+0.05F*sweep,0.12F,
                i%3==0 ? bright : edge,Material::Metal);
            }
          }
        }
        const auto identity=static_cast<std::uint32_t>(member.entity);
        const auto style=identity%5U;
        constexpr std::array<Point,5> skin_tones{{{1.0F,0.86F,0.72F},{0.81F,0.58F,0.40F},
          {0.58F,0.35F,0.23F},{0.95F,0.75F,0.58F},{0.72F,0.48F,0.34F}}};
        const auto emit_character_part=[&](battlefield_content::Part part,
                                           const battlefield_atlas::Region* detail_region=nullptr) {
          if(!hostile) {
            const float stature=0.94F+0.03F*static_cast<float>(style);
            const float breadth=0.94F+0.035F*static_cast<float>((identity/5U)%5U);
            part.at[0]*=breadth; part.size[0]*=breadth;
            part.at[1]*=stature; part.size[1]*=stature;
            if(part.id=="head" || part.id.ends_with("_arm")) part.tint=skin_tones[style];
          }
          if(hostile && !visual.frozen && member.alive) {
            if(part.id.find("satellite_")!=std::string_view::npos) {
              const float x=part.at[0], z=part.at[2];
              part.at[0]=x*std::cos(phase)-z*std::sin(phase);
              part.at[2]=x*std::sin(phase)+z*std::cos(phase);
            }
            if(part.id.find("tentacle_")!=std::string_view::npos ||
               part.id.find("segment_")!=std::string_view::npos)
              part.at[1]+=0.055F*std::sin(phase*2+part.at[0]*4+part.at[2]*3);
            if(part.id.find("leg_")!=std::string_view::npos || part.id.find("paw_")!=std::string_view::npos)
              part.at[2]+=0.035F*std::sin(phase*3+part.at[0]*4+part.at[2]*5);
          }
          const float facing=hostile && !portrait ? -1.0F : 1.0F;
          part.at[0]=anchor[0]+part.at[0]*facing;
          part.at[1]+=anchor[1];
          part.at[2]=anchor[2]+part.at[2]*facing;
          part.at[1]+=idle+pose.lift;
          part.at[2]+=(pose.forward-recoil)*facing;
          if(!visual.frozen && part.id.find("wing")!=std::string_view::npos)
            part.at[1]+=0.12F*std::sin(phase*3.0F);
          if(part.id.find("arm")!=std::string_view::npos || part.id=="sword" ||
              part.id=="sword_guard" || part.id=="staff" || part.id=="axe" || part.id=="bow") {
            part.at[1]+=0.20F*std::abs(pose.swing);
            part.at[2]+=0.22F*pose.swing*facing;
          }
          if(!hostile) {
            using Slot=fl::loot::EquipmentSlot;
            std::optional<Slot> gear_slot;
            if(part.id=="helmet" || part.id=="cloth_helm" || part.id=="leather_helm")
              gear_slot=Slot::helm;
            else if(part.id=="torso" || part.id=="plate_chest" || part.id=="leather_chest" || part.id=="robe_skirt")
              gear_slot=Slot::chest;
            else if(part.id.ends_with("_boot")) gear_slot=Slot::boots;
            else if(part.id.ends_with("_shoulder"))
              gear_slot=appearance.sleeves==ArmorVisual::Plate ? Slot::sleeves : Slot::chest;
            else if(part.id=="shield" || part.id=="focus") gear_slot=Slot::offhand;
            else if(part.id=="sword" || part.id=="sword_guard" || part.id=="axe" ||
                    part.id=="staff" || part.id=="bow") gear_slot=Slot::mainhand;
            else if(part.id=="cape") gear_slot=Slot::cape;
            if(gear_slot) {
              if(const auto rgb=appearance.color(*gear_slot))
                part.tint={rgb->red/255.0F,rgb->green/255.0F,rgb->blue/255.0F};
            }
          }
          if(visual.frozen) {
            constexpr Point frost{0.38F,0.78F,1.0F};
            for(std::size_t i=0;i<3;++i) part.tint[i]=0.38F*part.tint[i]+0.62F*frost[i];
          }
          if(visual.tint) {
            const auto tint=*visual.tint;
            const Point color{tint.red/255.0F,tint.green/255.0F,tint.blue/255.0F};
            const float strength=visual.hit ? 0.75F : 0.30F;
            for(std::size_t i=0;i<3;++i) part.tint[i]=part.tint[i]*(1-strength)+color[i]*strength;
          }
          const auto* region=part.texture.empty() ? detail_region : battlefield_atlas::find(part.texture);
          auto& group=groups[region ? atlas_batch : static_cast<std::size_t>(part.material)];
          const auto first=group.size();
          emit_textured_part(part,facing,region);
          if(pose.collapse>0) {
            const float a=pose.collapse*1.5707963F;
            const float c=std::cos(a), t=std::sin(a);
            for(std::size_t i=first;i<group.size();++i) {
              auto& v=group[i];
              const float y=v.y-effect_anchor[1],z=v.z-effect_anchor[2];
              v.y=effect_anchor[1]+y*c-z*t*facing;
              v.z=effect_anchor[2]+y*t*facing+z*c;
              const float ny=v.ny,nz=v.nz;
              v.ny=ny*c-nz*t*facing; v.nz=ny*t*facing+nz*c;
            }
          }
        };
        if(hostile) {
          const auto parts=member.monster ? battlefield_content::monster_parts(*member.monster) :
            std::span<const battlefield_content::Part>{battlefield_content::scarecrow};
          for(const auto& part:parts) emit_character_part(part);
          continue;
        }
        const auto variant=[&](std::string_view id) {
          for(const auto& part:battlefield_content::gear_variants)
            if(part.id==id) { emit_character_part(part); return; }
        };
        const auto detail=[&](std::string_view id) {
          for(const auto& part:battlefield_content::hero_details)
            if(part.id==id) {
              emit_character_part(part,part.texture.empty() ? hero_detail_texture(id) : nullptr);
              return;
            }
        };
        for(auto part:battlefield_content::chibi) {
          if(!hostile) {
            if(part.id=="helmet" && appearance.head!=ArmorVisual::Plate) continue;
            if(part.id=="torso" && (appearance.chest==ArmorVisual::Leather || appearance.chest==ArmorVisual::Plate)) continue;
            if(part.id.ends_with("_shoulder") && appearance.sleeves!=ArmorVisual::Plate && appearance.chest!=ArmorVisual::Plate) continue;
            if(part.id=="shield" && appearance.offhand!=HandVisual::Shield) continue;
            if((part.id=="sword" || part.id=="sword_guard") && appearance.mainhand!=HandVisual::Blade) continue;
            if(part.id.ends_with("_boot") && appearance.boots==ArmorVisual::Plate) {
              part.material=Material::Metal; part.tint={0.72F,0.78F,0.89F};
            }
          }
          emit_character_part(part);
        }
        if(!hostile) {
          using Slot=fl::loot::EquipmentSlot;
          if(appearance.head==ArmorVisual::Bare) {
            if(style==0U || style==3U) detail("hair_short");
            if(style==1U) detail("hair_long");
            if(style==2U) detail("hair_crest");
            if(style==3U || style==4U) detail("beard");
          }
          if(appearance.chest==ArmorVisual::Cloth) { detail("robe_skirt"); detail("robe_sash"); }
          if(appearance.chest==ArmorVisual::Leather) { detail("leather_belt"); detail("leather_buckle"); }
          if(appearance.chest==ArmorVisual::Plate && appearance.tier(Slot::chest)>=fl::loot::Tier::fine)
            detail("plate_crest");
          if(appearance.mainhand==HandVisual::Staff && appearance.tier(Slot::mainhand)>=fl::loot::Tier::sturdy)
            detail("staff_gem");
          if(appearance.mainhand==HandVisual::Blade && appearance.tier(Slot::mainhand)>=fl::loot::Tier::fine)
            detail("blade_gem");
          if(appearance.head==ArmorVisual::Cloth) variant("cloth_helm");
          if(appearance.head==ArmorVisual::Leather) variant("leather_helm");
          if(appearance.chest==ArmorVisual::Plate) variant("plate_chest");
          if(appearance.chest==ArmorVisual::Leather) variant("leather_chest");
          if(appearance.mainhand==HandVisual::Axe) { variant("staff"); variant("axe"); }
          if(appearance.mainhand==HandVisual::Staff) variant("staff");
          if(appearance.mainhand==HandVisual::Bow) variant("bow");
          if(appearance.offhand!=HandVisual::Empty && appearance.offhand!=HandVisual::Shield) variant("focus");
          if(appearance.cape) variant("cape");
        }
      }
    };
    place(roster.heroes,false);
    place(roster.enemies,true);
    // A party-level pedestal occupies the open central lane, independent of
    // the monster that dropped the item or the lifetime of its encounter.
    for(std::size_t i=0;i<roster.loot.size();++i) {
      const auto& loot=roster.loot[i];
      using T=fl::loot::Tier;
      constexpr std::array<Point,7> colors{{{0.62F,0.65F,0.69F},{0.85F,0.88F,0.93F},
        {0.36F,1,0.48F},{0.32F,0.70F,1},{0.78F,0.38F,1},{1,0.74F,0.20F},{1,0.30F,0.48F}}};
      const Point tint=loot.unique ? Point{1,0.83F,0.30F} : colors[static_cast<std::size_t>(loot.tier)];
      const float p=loot.progress;
      const float fade=std::min(1.0F,(1-p)*5.0F);
      const float x=(static_cast<float>(i)-0.5F*static_cast<float>(roster.loot.size()-1))*1.9F;
      const bool rare=loot.unique || loot.tier>=T::fine;
      const float lift=0.45F+0.38F*std::sin(p*3.14159265F);
      constexpr float tau=6.2831853F;
      const int sparks=rare ? 24 : 10;
      for(int j=0;j<sparks;++j) {
        const float u=static_cast<float>(j)/static_cast<float>(sparks);
        const float a=tau*u+p*9.0F;
        const float rise=std::fmod(u+p*1.8F,1.0F);
        const float radius=(0.40F+0.28F*rise)*(rare ? 1.3F : 0.8F);
        const float size=(0.045F+0.035F*std::abs(std::sin(a*3)))*fade;
        box(x+radius*std::cos(a),0.14F+rise*(rare ? 2.7F : 1.4F),radius*std::sin(a),
          size,size*2.2F,size,tint,Material::Metal);
      }
      // Faceted floating drop marker and a tier-colored segmented beam.
      const Point top{x,lift+0.42F,0}, bottom{x,lift-0.30F,0};
      const float radius=0.24F*fade;
      for(int j=0;j<4;++j) {
        const float a=tau*static_cast<float>(j)/4.0F+p*7.0F;
        const float b=a+tau/4;
        const Point first{x+radius*std::cos(a),lift,radius*std::sin(a)};
        const Point next{x+radius*std::cos(b),lift,radius*std::sin(b)};
        triangle(first,next,top,tint,Material::Metal,{0,0},{1,0},{0.5F,1});
        triangle(next,first,bottom,tint,Material::Metal,{0,0},{1,0},{0.5F,1});
      }
      if(rare) {
        for(int j=0;j<7;++j) {
          const float u=static_cast<float>(j)/7.0F;
          box(x,0.12F+u*2.6F,0,0.10F*fade,0.24F,0.10F*fade,tint,Material::Metal);
        }
      }
    }
    }
    std::vector<Vertex> result;
    for(std::size_t i=0;i<groups.size();++i) {
      batches_[i]={static_cast<Uint32>(result.size()),static_cast<Uint32>(groups[i].size())};
      result.insert(result.end(),groups[i].begin(),groups[i].end());
    }
    if((gallery_index || portrait) && !result.empty()) {
      float low=result.front().y, high=low, radius=0;
      for(const auto& v:result) {
        low=std::min(low,v.y); high=std::max(high,v.y);
        radius=std::max(radius,std::sqrt(v.x*v.x+v.z*v.z));
      }
      gallery_center_y_=(low+high)*0.5F;
      gallery_radius_=std::max(0.1F,std::sqrt(radius*radius+(high-low)*(high-low)*0.25F));
    }
    return result;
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
    info.num_samplers=stage==SDL_GPU_SHADERSTAGE_FRAGMENT ? 1U : 0U;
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
    const std::array<SDL_GPUVertexAttribute,4> attributes{{
      {0,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,0},
      {1,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,r)},
      {2,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,offsetof(Vertex,u)},
      {3,0,SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,offsetof(Vertex,nx)}
    }};
    SDL_GPUColorTargetDescription target{}; target.format=color_format;
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader=vs; info.fragment_shader=fs;
    info.vertex_input_state={&buffer,1,attributes.data(),4};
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
    materials_[0]=upload_png(device_,ground_png,sizeof(ground_png));
    materials_[1]=upload_png(device_,cloth_png,sizeof(cloth_png));
    materials_[2]=upload_png(device_,metal_png,sizeof(metal_png));
    materials_[atlas_batch]=upload_png(device_,battlefield_atlas_png,sizeof(battlefield_atlas_png));
    for(auto* material:materials_) if (!material) return fail("PNG material");
    SDL_GPUSamplerCreateInfo sampler{};
    sampler.min_filter=SDL_GPU_FILTER_LINEAR; sampler.mag_filter=SDL_GPU_FILTER_LINEAR;
    sampler.mipmap_mode=SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler.address_mode_u=SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler.address_mode_v=SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler.address_mode_w=SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler_=SDL_CreateGPUSampler(device_,&sampler);
    if (!sampler_) return fail("Material sampler");
    return true;
  }
  bool upload_geometry(const BattlefieldRoster& roster,std::optional<std::size_t> gallery_index,float angle,bool portrait) {
    const auto mesh=geometry(roster,gallery_index,angle,portrait);
    const auto bytes=static_cast<Uint32>(mesh.size()*sizeof(Vertex));
    if(bytes==0) return fail("Empty battlefield geometry");
    if(bytes>vertex_capacity_ || !vertices_ || !vertex_upload_) {
      if(vertices_) SDL_ReleaseGPUBuffer(device_,vertices_);
      if(vertex_upload_) SDL_ReleaseGPUTransferBuffer(device_,vertex_upload_);
      vertex_capacity_=std::max(bytes,vertex_capacity_+vertex_capacity_/2);
      SDL_GPUBufferCreateInfo bi{}; bi.usage=SDL_GPU_BUFFERUSAGE_VERTEX; bi.size=vertex_capacity_;
      vertices_=SDL_CreateGPUBuffer(device_,&bi);
      SDL_GPUTransferBufferCreateInfo ti{}; ti.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD; ti.size=vertex_capacity_;
      vertex_upload_=SDL_CreateGPUTransferBuffer(device_,&ti);
      if(!vertices_ || !vertex_upload_) return fail("Vertex allocation");
    }
    auto* mapped=SDL_MapGPUTransferBuffer(device_,vertex_upload_,true);
    if (!mapped) return fail("Map");
    std::memcpy(mapped,mesh.data(),bytes);
    SDL_UnmapGPUTransferBuffer(device_,vertex_upload_);
    auto* commands=SDL_AcquireGPUCommandBuffer(device_);
    if (!commands) return fail("Upload command");
    auto* copy=SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTransferBufferLocation from{vertex_upload_,0};
    const SDL_GPUBufferRegion to{vertices_,0,bytes};
    SDL_UploadToGPUBuffer(copy,&from,&to,true);
    SDL_EndGPUCopyPass(copy);
    const bool submitted=SDL_SubmitGPUCommandBuffer(commands);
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
    if (vertex_upload_) SDL_ReleaseGPUTransferBuffer(device_,vertex_upload_);
    if (pipeline_) SDL_ReleaseGPUGraphicsPipeline(device_,pipeline_);
    if (sampler_) SDL_ReleaseGPUSampler(device_,sampler_);
    for(auto* material:materials_) if (material) SDL_ReleaseGPUTexture(device_,material);
  }
  std::optional<std::pair<entt::entity, bool>> combatant_at(float x, float y) const {
    const HitRegion* closest = nullptr;
    for (const auto& region : hit_regions_)
      if (region.bounds.contains(x, y) && (!closest || region.depth < closest->depth))
        closest = &region;
    return closest ? std::optional{std::pair{closest->entity, closest->hostile}} : std::nullopt;
  }
  bool draw_portrait(SDL_Renderer* renderer, Rect bounds, const BattlefieldOccupant& actor,
                     bool hostile) {
    BattlefieldRoster roster;
    (hostile ? roster.enemies : roster.heroes).front() = actor;
    return draw(renderer, bounds, roster, std::nullopt, 3.14159265F, true);
  }
  bool draw(SDL_Renderer* renderer,Rect bounds,const BattlefieldRoster& roster,
            std::optional<std::size_t> gallery_index=std::nullopt,float angle=0,bool portrait=false) {
    hit_regions_.clear();
    if (!error_.empty()) return false;
    if (!device_ && !initialize(renderer)) return false;
    if (bounds.w<1 || bounds.h<1) return false;
    if(!gallery_index && !portrait) angle=static_cast<float>(roster.beat%7200ULL)/static_cast<float>(seerin::BEATS_PER_SEC);
    if (!roster_ || *roster_!=roster || gallery_index_!=gallery_index ||
        portrait_mode_ != portrait || (!gallery_index && angle!=gallery_angle_)) {
      if (!upload_geometry(roster,gallery_index,angle,portrait)) return false;
      roster_=roster;
      gallery_index_=gallery_index;
      gallery_angle_=angle;
      portrait_mode_=portrait;
    }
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
    const auto camera=(gallery_index || portrait) ? BattlefieldCamera::gallery(aspect,angle,gallery_radius_,gallery_center_y_)
      : BattlefieldCamera::battlefield(aspect,battlefield_low_,battlefield_high_);
    for (const auto& actor : actor_anchors_) {
      const auto& p = actor.position;
      const auto low = camera.project({p[0] - 0.7F, p[1], p[2]});
      const auto high = camera.project({p[0] + 0.7F, p[1] + 2.3F, p[2]});
      const float x = bounds.x + (1 + low[0]) * bounds.w / 2;
      const float y = bounds.y + (1 - high[1]) * bounds.h / 2;
      hit_regions_.push_back({actor.entity, {x, y, (high[0] - low[0]) * bounds.w / 2,
                                            (high[1] - low[1]) * bounds.h / 2},
                              low[2], actor.hostile});
    }
    SDL_PushGPUVertexUniformData(commands,0,camera.rows.data(),sizeof(camera.rows));
    auto* pass=SDL_BeginGPURenderPass(commands,&ct,1,&dt);
    SDL_BindGPUGraphicsPipeline(pass,pipeline_);
    const SDL_GPUBufferBinding binding{vertices_,0};
    SDL_BindGPUVertexBuffers(pass,0,&binding,1);
    for(std::size_t i=0;i<batches_.size();++i) {
      const SDL_GPUTextureSamplerBinding material{materials_[i],sampler_};
      SDL_BindGPUFragmentSamplers(pass,0,&material,1);
      SDL_DrawGPUPrimitives(pass,batches_[i].count,1,batches_[i].first,0);
    }
    SDL_EndGPURenderPass(pass);
    if (!SDL_SubmitGPUCommandBuffer(commands)) return fail("Frame submit");
    const SDL_FRect dest{bounds.x,bounds.y,bounds.w,bounds.h};
    if(!SDL_RenderTexture(renderer,image_,nullptr,&dest)) return fail("Composite");
    if(!gallery_index && !portrait) {
      float y=bounds.y+8.0F;
      for(auto it=roster.loot.rbegin();it!=roster.loot.rend();++it) {
        using T=fl::loot::Tier;
        constexpr std::array<Color,7> colors{{{160,166,176},{220,226,237},{92,255,122},
          {82,179,255},{199,97,255},{255,189,51},{255,77,122}}};
        const Color tint=it->unique ? Color{255,212,77} : colors[static_cast<std::size_t>(it->tier)];
        const auto value=std::string(it->unique ? "UNIQUE! " : "LOOT! ")+it->name;
        const auto max_chars=static_cast<std::size_t>(std::max(0.0F,(bounds.w-8.0F)/theme::glyph_width));
        const auto shown=value.substr(0,max_chars);
        const float x=bounds.x+(bounds.w-static_cast<float>(shown.size())*theme::glyph_width)*0.5F;
        if(bounds.contains(x,y) && bounds.contains(x+static_cast<float>(shown.size())*theme::glyph_width,y+8)) {
          label(renderer,x+1,y+1,shown,{0,0,0});
          label(renderer,x,y,shown,tint);
        }
        y+=11.0F;
      }
    }
    for(const auto& entry:level_labels_) {
      const auto p=camera.project(entry.position);
      const std::string_view value=entry.text;
      const float x=bounds.x+bounds.w*(0.5F+0.5F*p[0])-static_cast<float>(value.size())*theme::glyph_width*0.5F;
      const float y=std::clamp(bounds.y+bounds.h*(0.5F-0.5F*p[1]),bounds.y,bounds.y+bounds.h-8.0F);
      if(bounds.contains(x,y) && bounds.contains(x+static_cast<float>(value.size())*theme::glyph_width,y+8)) {
        label(renderer,x+1,y+1,value,{0,0,0});
        label(renderer,x,y,value,entry.color);
      }
    }
    for(const auto& number:floating_numbers_) {
      const auto p=camera.project(number.position);
      const float x=bounds.x+bounds.w*(0.5F+0.5F*p[0]);
      const float y=bounds.y+bounds.h*(0.5F-0.5F*p[1]);
      const auto value=std::to_string(number.amount);
      const float left=x-static_cast<float>(value.size())*theme::glyph_width*0.5F;
      if(bounds.contains(left,y) && bounds.contains(left+static_cast<float>(value.size())*theme::glyph_width,y+8)) {
        label(renderer,left+1,y+1,value,{0,0,0});
        label(renderer,left,y,value,number.color);
      }
    }
    return true;
  }
  const std::string& error() const { return error_; }
};
} // namespace fl::mobile
