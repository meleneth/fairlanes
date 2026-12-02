#pragma once
#include <entt/entity/registry.hpp>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>
#include "fl/ecs/components/casting_skill.hpp"
#include "fl/ecs/components/poison.hpp"
#include "fl/ecs/components/dire_bleed.hpp"
#include "fl/ecs/components/freeze.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/skills/skill_visuals.hpp"

namespace fl::mobile {
struct BattlefieldDecal {
  fl::presentation::DecalAnimationKind kind{};
  float progress{};
  fl::presentation::RgbColor color{};
  int hitpoints{};
  std::uint32_t seed{};
  bool looping{};
  bool operator==(const BattlefieldDecal&) const = default;
};
struct BattlefieldVisual {
  std::optional<fl::skills::SkillVisualArchetype> casting;
  std::optional<fl::presentation::RgbColor> tint;
  bool hit{};
  std::optional<float> level_up;
  bool poisoned{}, bleeding{}, frozen{};
  std::vector<BattlefieldDecal> decals;
  bool operator==(const BattlefieldVisual&) const = default;
};
inline BattlefieldVisual battlefield_visual(const entt::registry& reg,entt::entity entity,
    seerin::uWu now) {
  using namespace fl::ecs::components;
  BattlefieldVisual result;
  if(!reg.valid(entity)) return result;
  if(const auto* sparkle=reg.try_get<LevelUpSparkle>(entity)) {
    const float progress=sparkle->progress(now);
    if(progress<1.0F) result.level_up=progress;
  }
  result.poisoned=reg.all_of<Poison>(entity);
  result.bleeding=reg.all_of<DireBleed>(entity);
  result.frozen=reg.all_of<Freeze>(entity);
  if(const auto* cast=reg.try_get<CastingSkill>(entity))
    result.casting=fl::skills::visual_spec_for(cast->skill).archetype;
  if(const auto* flash=reg.try_get<DamageFlash>(entity)) {
    result.hit=true; result.tint=flash->color;
  } else if(const auto* glow=reg.try_get<ActiveGlow>(entity)) {
    result.tint=glow->color;
  } else if(const auto* status=reg.try_get<StatusTint>(entity)) {
    result.tint=status->body_color;
  }
  if(const auto* underlays=reg.try_get<CombatantUnderlayDecals>(entity)) {
    for(const auto& effect:underlays->effects) {
      if(effect.animation_kind!=fl::presentation::DecalAnimationKind::Starfire) continue;
      result.decals.push_back({effect.animation_kind,effect.simulation_loop_progress(now),
        effect.config.color.value_or(fl::presentation::RgbColor{255,210,110}),
        effect.config.hitpoints,effect.config.seed,true});
    }
  }
  if(const auto* decals=reg.try_get<CombatantDecals>(entity)) {
    for(const auto& effect:decals->effects) {
      const float progress=effect.simulation_progress(now);
      if(progress>=1.0F) continue;
      result.decals.push_back({effect.animation_kind,progress,
        effect.config.color.value_or(fl::presentation::RgbColor{255,210,110}),
        effect.config.hitpoints,effect.config.seed,false});
    }
  }
  return result;
}
} // namespace fl::mobile
