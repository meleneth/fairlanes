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
  for(int i=0;i<style.count;++i) {
    const float u=static_cast<float>(i)/static_cast<float>(style.count);
    const float a=2.0F*std::numbers::pi_v<float>*u;
    float radius=style.radius*(0.15F+0.85F*p);
    float height=0.55F+style.lift*p;
    EffectPoint size{0.09F*fade+0.02F,0.09F*fade+0.02F,0.09F*fade+0.02F};
    switch(style.shape) {
    case EffectShape::Spark: height+=0.25F*std::sin(a*3.0F); break;
    case EffectShape::Ring: height=0.15F+style.lift*p; break;
    case EffectShape::Pillar: radius*=0.7F; height+=0.3F*std::sin(a); size[1]*=4.5F; break;
    case EffectShape::Arc: height+=0.5F*std::sin(a); size[0]*=2.5F; break;
    case EffectShape::Cloud: radius*=0.8F; size={0.16F*fade+0.04F,0.12F*fade+0.04F,0.16F*fade+0.04F}; break;
    }
    emit(EffectPoint{anchor[0]+radius*std::cos(a),anchor[1]+height,anchor[2]+radius*std::sin(a)},size,tint);
  }
}
} // namespace fl::mobile
