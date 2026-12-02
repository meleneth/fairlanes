#pragma once
#include <entt/entity/registry.hpp>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>
#include <string>
#include "fl/ecs/systems/combatant_status_visuals.hpp"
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
struct BattlefieldStatusLabel {
  std::string text;
  fl::presentation::RgbColor color;
  bool operator==(const BattlefieldStatusLabel&) const = default;
};
struct BattlefieldVisual {
  std::optional<fl::skills::SkillVisualArchetype> casting;
  std::optional<fl::presentation::RgbColor> tint;
  bool hit{};
  std::optional<float> level_up;
  bool poisoned{}, bleeding{}, frozen{};
  std::vector<BattlefieldDecal> decals;
  std::vector<BattlefieldStatusLabel> statuses;
  bool operator==(const BattlefieldVisual&) const = default;
};
inline BattlefieldVisual battlefield_visual(entt::registry& reg,entt::entity entity,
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
  using namespace fl::ecs::systems;
  for(const auto& status:combatant_status_visuals(reg,entity)) {
    if(status.layer==CombatantVisualLayer::StatusText || status.status_kind) {
      result.statuses.push_back({status.label,status.color.value_or(
        fl::presentation::RgbColor{180,220,255})});
    }
    if(!status.decal) continue;
    const auto& effect=*status.decal;
    // Observe is a passive TUI underlay while equipped, not a continuous
    // world-space cast effect. Keep transient Observe decals below intact.
    if(effect.animation_kind==fl::presentation::DecalAnimationKind::Observe) continue;
    auto color=fl::presentation::RgbColor{255,210,110};
    if(status.status_kind) {
      switch(*status.status_kind) {
      case CombatStatusKind::Shield: color={100,190,255}; break;
      case CombatStatusKind::Haste: color={120,255,170}; break;
      case CombatStatusKind::Slow: color={170,130,255}; break;
      default: break;
      }
    }
    result.decals.push_back({effect.animation_kind,effect.simulation_loop_progress(now),
      effect.config.color.value_or(color),effect.config.hitpoints,effect.config.seed,true});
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
