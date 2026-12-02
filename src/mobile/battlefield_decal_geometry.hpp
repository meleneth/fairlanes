#pragma once
#include "battlefield_visuals.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace fl::mobile {
using EffectPoint=std::array<float,3>;
enum class EffectShape { Spark, Ring, Pillar, Arc, Cloud };
struct EffectStyle { EffectShape shape; int count; float radius; float lift; };
constexpr EffectStyle effect_style(fl::presentation::DecalAnimationKind kind) {
  using K=fl::presentation::DecalAnimationKind;
  switch(kind) {
  case K::HitpointNumber: return {EffectShape::Spark,0,0,0};
  case K::Impact: case K::Bite: case K::Projectile: return {EffectShape::Spark,8,0.85F,0.3F};
  case K::Slash: case K::Sweep: return {EffectShape::Arc,9,1.0F,0.15F};
  case K::Heal: case K::Cleanse: case K::HolyNova: case K::Aura: case K::Observe:
    return {EffectShape::Ring,16,1.0F,0.7F};
  case K::FlameWave: case K::Burst: case K::BloodBloom: case K::Starfire:
    return {EffectShape::Spark,16,1.3F,1.0F};
  case K::Shock: case K::Beam: case K::Glitch: case K::RocksFall:
    return {EffectShape::Pillar,7,0.65F,1.3F};
  case K::PoisonCloud: case K::Field: case K::VoidRipple:
    return {EffectShape::Cloud,12,1.15F,0.6F};
  case K::FrostCrack: return {EffectShape::Ring,14,1.2F,0.1F};
  }
  return {EffectShape::Spark,8,0.8F,0.3F};
}
// Pure presentation sampling, no RNG consumption or simulation mutations.
template<class Emit>
void sample_battlefield_decal(const BattlefieldDecal& decal,EffectPoint anchor,Emit emit) {
  const auto style=effect_style(decal.kind);
  const float p=std::clamp(decal.progress,0.0F,1.0F);
  if(p>=1.0F) return;
  const float fade=1.0F-p;
  const auto c=decal.color;
  const EffectPoint tint{c.red/255.0F,c.green/255.0F,c.blue/255.0F};
  using K=fl::presentation::DecalAnimationKind;
  const auto particle=[&](float x,float y,float z,EffectPoint size,EffectPoint color) {
    emit(EffectPoint{anchor[0]+x,anchor[1]+y,anchor[2]+z},size,color);
  };
  const EffectPoint white{1,0.95F,0.8F};
  constexpr float pi=std::numbers::pi_v<float>;
  // Translate the TUI's recognizable silhouettes into world-space geometry.
  switch(decal.kind) {
  case K::FlameWave: {
    // Like the terminal version, an ignition front travels across each victim.
    // Each column ages independently: blue lip, violet/red, orange/yellow, embers.
    constexpr std::array<float,6> stops{0.0F,0.10F,0.30F,0.48F,0.75F,1.0F};
    constexpr std::array<EffectPoint,6> colors{{
      {0.10F,0.12F,0.85F},{0.45F,0.14F,0.95F},{1.0F,0.14F,0.04F},
      {1.0F,0.48F,0.06F},{1.0F,0.90F,0.28F},{0.56F,0.24F,0.04F}}};
    const auto heat_color=[&](float age) {
      std::size_t band=0;
      while(band+2<stops.size() && age>stops[band+1]) ++band;
      const float f=std::clamp((age-stops[band])/(stops[band+1]-stops[band]),0.0F,1.0F);
      EffectPoint rgb{};
      for(std::size_t k=0;k<rgb.size();++k)
        rgb[k]=std::lerp(colors[band][k],colors[band+1][k],f);
      return rgb;
    };
    constexpr int columns=13;
    constexpr int layers=7;
    const float front=p*1.8F-0.12F;
    for(int i=0;i<columns;++i) {
      const float u=static_cast<float>(i)/static_cast<float>(columns-1);
      const float passed=front-u;
      if(passed<0 || passed>=0.85F) continue;
      const float age=passed/0.85F;
      const float cooling=std::exp(-1.35F*age)*(1-age);
      const float phase=static_cast<float>(i)*2.39996F;
      const float effect_height=(0.8F+1.9F*cooling)*(0.8F+0.2F*std::sin(phase+p*24));
      const float x=(u-0.5F)*2.6F;
      for(int j=0;j<layers;++j) {
        const float v=static_cast<float>(j)/static_cast<float>(layers-1);
        const float y=effect_height*v;
        const float curl=0.18F*v*std::sin(phase+v*7+p*20);
        const float flame_width=(0.29F-0.20F*v)*std::sqrt(cooling);
        const auto rgb=heat_color(std::clamp(age+v*0.13F,0.0F,1.0F));
        for(float side:{-1.0F,1.0F})
          particle(x+curl,y,side*(0.58F+0.16F*std::sin(phase+v*3)),
            {flame_width,0.16F+0.32F*cooling*(1-v),flame_width},rgb);
      }
      if(age>0.25F) {
        const float ember=std::sin(phase+p*13);
        particle(x+0.27F*ember,effect_height+0.55F*age,0.65F,
          {0.07F*cooling+0.025F,0.12F*cooling+0.03F,0.06F},heat_color(age));
      }
    }
    return;
  }
  case K::Slash: {
    const float front=std::min(1.0F,p/0.62F);
    for(int i=0;i<24;++i) {
      const float u=static_cast<float>(i)/23.0F;
      if(u>front) break;
      const float a=pi*u;
      particle(1.35F*(2*u-1),0.9F+0.85F*std::sin(a)+0.35F*(0.5F-u),0.48F,
        {0.15F,0.18F*fade+0.035F,0.09F},front-u<0.12F?white:tint);
    }
    return;
  }
  case K::Bite: {
    const float close=std::sin(pi*std::min(1.0F,p/0.95F));
    for(int i=0;i<7;++i) {
      const float x=(static_cast<float>(i)-3.0F)*0.24F;
      for(float side:{-1.0F,1.0F}) {
        const float y=1.0F+side*(0.15F+0.78F*(1-close));
        particle(x,y,0.55F,{0.13F,0.28F*fade+0.08F,0.14F},white);
      }
    }
    return;
  }
  case K::Observe: {
    const float open=std::min(1.0F,p/0.24F)*fade;
    for(int i=0;i<32;++i) {
      const float a=2*pi*static_cast<float>(i)/32.0F;
      particle(0.98F*std::cos(a),2.1F+0.48F*open*std::sin(a),0.15F,
        {0.13F,0.11F,0.08F},white);
    }
    particle(0.15F*std::sin(p*9),2.1F,0.16F,{0.35F,0.55F*open,0.15F},tint);
    particle(0.15F*std::sin(p*9),2.1F,0.28F,{0.13F,0.32F*open,0.08F},{0.03F,0.02F,0.08F});
    return;
  }
  case K::Sweep: case K::Cleanse: {
    const float z=1.4F-2.8F*p;
    for(int i=0;i<25;++i) {
      const float u=static_cast<float>(i)/24.0F;
      particle((u-0.5F)*3.2F,0.8F+0.3F*std::sin(pi*u),z,
        {0.15F,0.15F+0.24F*fade,0.14F},i%4==0?white:tint);
    }
    return;
  }
  case K::RocksFall: {
    for(int i=0;i<9;++i) {
      const float a=static_cast<float>(i)*2.39996F;
      const float t=std::clamp(p*1.5F-static_cast<float>(i)*0.045F,0.0F,1.0F);
      if(t<=0 || t>=1) continue;
      particle(std::cos(a)*0.9F,0.2F+3.0F*(1-t*t),std::sin(a)*0.9F,
        {0.28F,0.32F,0.25F},tint);
    }
    return;
  }
  case K::Shock: case K::Glitch: {
    for(int i=0;i<18;++i) {
      const float u=static_cast<float>(i)/17.0F;
      const float jitter=std::sin(static_cast<float>(i)*7.13F+std::floor(p*14)*3.1F);
      particle(jitter*0.52F,0.2F+u*2.6F,0.35F,{0.15F,0.22F,0.13F},i%3==0?white:tint);
    }
    return;
  }
  case K::Heal: case K::HolyNova: {
    for(int i=0;i<24;++i) {
      const float a=static_cast<float>(i)*2.39996F+p*3;
      const float u=static_cast<float>(i%8)/8.0F;
      particle(std::cos(a)*(0.9F-0.3F*p),0.2F+2.1F*std::fmod(u+p,1.0F),std::sin(a)*0.9F,
        {0.12F,0.25F*fade+0.06F,0.12F},i%4==0?white:tint);
    }
    return;
  }
  case K::VoidRipple: case K::Aura: case K::FrostCrack: {
    const float radius=decal.kind==K::VoidRipple?1.6F*(1-p)+0.12F:
      decal.kind==K::Aura?0.95F+0.2F*std::sin(2*pi*p):0.2F+1.5F*p;
    for(int i=0;i<40;++i) {
      const float a=2*pi*static_cast<float>(i)/40.0F;
      particle(radius*std::cos(a),0.12F+0.15F*fade,radius*std::sin(a),
        {0.18F,0.08F+0.09F*fade,0.18F},i%5==0?white:tint);
    }
    return;
  }
  default: break;
  }
  for(int i=0;i<style.count;++i) {
    const float u=static_cast<float>(i)/static_cast<float>(style.count);
    const float a=2.0F*std::numbers::pi_v<float>*u;
    float radius=style.radius*(0.15F+0.85F*p);
    float effect_height=0.55F+style.lift*p;
    EffectPoint size{0.16F*fade+0.035F,0.16F*fade+0.035F,0.16F*fade+0.035F};
    switch(style.shape) {
    case EffectShape::Spark: effect_height+=0.25F*std::sin(a*3.0F); break;
    case EffectShape::Ring: effect_height=0.15F+style.lift*p; break;
    case EffectShape::Pillar: radius*=0.7F; effect_height+=0.3F*std::sin(a); size[1]*=4.5F; break;
    case EffectShape::Arc: effect_height+=0.5F*std::sin(a); size[0]*=2.5F; break;
    case EffectShape::Cloud: radius*=0.8F; size={0.16F*fade+0.04F,0.12F*fade+0.04F,0.16F*fade+0.04F}; break;
    }
    emit(EffectPoint{anchor[0]+radius*std::cos(a),anchor[1]+effect_height,anchor[2]+radius*std::sin(a)},size,tint);
  }
}
} // namespace fl::mobile
