#pragma once
#include <entt/entity/registry.hpp>
#include <array>
#include <optional>
#include <vector>
#include "fl/ecs/components/casting_skill.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/skills/skill_visuals.hpp"

namespace fl::mobile {
struct BattlefieldDecal {
  fl::presentation::DecalAnimationKind kind{};
  float progress{};
  fl::presentation::RgbColor color{};
  int hitpoints{};
  bool operator==(const BattlefieldDecal&) const = default;
};
struct BattlefieldVisual {
  std::optional<fl::skills::SkillVisualArchetype> casting;
  std::optional<fl::presentation::RgbColor> tint;
  bool hit{};
  std::vector<BattlefieldDecal> decals;
  bool operator==(const BattlefieldVisual&) const = default;
};
inline BattlefieldVisual battlefield_visual(const entt::registry& reg,entt::entity entity,
    fl::ecs::components::DecalEffect::Clock::time_point now) {
  using namespace fl::ecs::components;
  BattlefieldVisual result;
  if(!reg.valid(entity)) return result;
  if(const auto* cast=reg.try_get<CastingSkill>(entity))
    result.casting=fl::skills::visual_spec_for(cast->skill).archetype;
  if(const auto* flash=reg.try_get<DamageFlash>(entity)) {
    result.hit=true; result.tint=flash->color;
  } else if(const auto* glow=reg.try_get<ActiveGlow>(entity)) {
    result.tint=glow->color;
  } else if(const auto* status=reg.try_get<StatusTint>(entity)) {
    result.tint=status->body_color;
  }
  if(const auto* decals=reg.try_get<CombatantDecals>(entity)) {
    for(const auto& effect:decals->effects) {
      const float progress=effect.simulation_start ? effect.simulation_progress(decal_time(reg)) : effect.progress_at(now);
      if(progress>=1.0F) continue;
      result.decals.push_back({effect.animation_kind,progress,
        effect.config.color.value_or(fl::presentation::RgbColor{255,210,110}),
        effect.config.hitpoints});
    }
  }
  return result;
}
} // namespace fl::mobile
