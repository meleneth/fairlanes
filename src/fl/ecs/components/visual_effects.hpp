#pragma once

#include <algorithm>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include "fl/loot/tier.hpp"
#include <utility>
#include <vector>

#include <entt/entity/registry.hpp>
#include "fl/presentation/rgb_color.hpp"

#include "fl/presentation/decal_metadata.hpp"
#include "sr/uWu.hpp"

namespace fl::ecs::components {

struct ResolvedColorOverride {
  fl::presentation::RgbColor color;
};

struct ResolvedHPBarColorOverride {
  fl::presentation::RgbColor color;
};

struct ResolvedBackgroundColorOverride {
  fl::presentation::RgbColor color;
};

struct DamageFlash {
  fl::presentation::RgbColor color;
  seerin::uWu expires_at{};
};

// World-scoped presentation clock: never reset when an encounter changes.
struct DecalClock {
  seerin::uWu now{};
};
inline seerin::uWu decal_time(const entt::registry& reg) {
  const auto* clock=reg.ctx().find<DecalClock>();
  return clock ? clock->now : seerin::uWu{};
}

// Latest authoritative level-up; sampled against the world presentation clock.
struct LevelUpSparkle {
  seerin::uWu started{};
  static constexpr int duration_seconds = 3;
  [[nodiscard]] float progress(seerin::uWu now) const noexcept {
    constexpr auto ticks = duration_seconds * seerin::UWU_PER_BEAT.v * seerin::BEATS_PER_SEC;
    return std::clamp(static_cast<float>(now.v-started.v)/static_cast<float>(ticks),0.0F,1.0F);
  }
};

// Party-scoped so a drop remains visible after its source is destroyed.
struct LootCelebration {
  seerin::uWu started{};
  std::string name;
  fl::loot::Tier tier{};
  bool unique{};
  static constexpr int duration_seconds=4;
  [[nodiscard]] float progress(seerin::uWu now) const noexcept {
    constexpr auto ticks=duration_seconds*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC;
    return std::clamp(static_cast<float>(now.v-started.v)/static_cast<float>(ticks),0.0F,1.0F);
  }
};
struct LootCelebrations {
  static constexpr std::size_t capacity=4;
  std::vector<LootCelebration> entries;
};

struct DecalEffect {
  seerin::uWu expires_at{};
  std::chrono::milliseconds duration{1000};
  fl::presentation::DecalAnimationKind animation_kind{
      fl::presentation::DecalAnimationKind::FlameWave};
  fl::presentation::DecalConfig config{};
  int extra_height = 0;
  seerin::uWu simulation_start{};

  DecalEffect() = default;

  DecalEffect(seerin::uWu expires, seerin::uWu started,
              std::chrono::milliseconds effect_duration,
              fl::presentation::DecalAnimationKind kind =
                  fl::presentation::DecalAnimationKind::FlameWave,
              fl::presentation::DecalConfig effect_config = {}, int overscan_lines = 0)
      : expires_at(expires), duration(effect_duration), animation_kind(kind),
        config(std::move(effect_config)), extra_height(overscan_lines),
        simulation_start(started) {}

  [[nodiscard]] bool simulation_finished(seerin::uWu now) const noexcept {
    const auto ticks=duration.count()*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC/1000;
    return ticks<=0 || now.v-simulation_start.v>=ticks;
  }

  [[nodiscard]] float simulation_progress(seerin::uWu now) const noexcept {
    const auto ticks=duration.count()*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC/1000;
    if(ticks<=0) return 1.0F;
    const auto elapsed=now.v-simulation_start.v;
    return std::clamp(static_cast<float>(elapsed)/static_cast<float>(ticks),0.0F,1.0F);
  }

  [[nodiscard]] float simulation_loop_progress(seerin::uWu now) const noexcept {
    const auto ticks=duration.count()*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC/1000;
    if(ticks<=0) return 0.0F;
    const auto elapsed=now.v-simulation_start.v;
    return static_cast<float>((elapsed%ticks+ticks)%ticks)/static_cast<float>(ticks);
  }


};

struct CombatantUnderlayDecals {
  std::vector<DecalEffect> effects;

  CombatantUnderlayDecals() = default;
  explicit CombatantUnderlayDecals(DecalEffect effect) {
    effects.push_back(std::move(effect));
  }
};

struct CombatantDecals {
  std::vector<DecalEffect> effects;

  CombatantDecals() = default;
  explicit CombatantDecals(DecalEffect effect) {
    effects.push_back(std::move(effect));
  }
};

inline void add_combatant_decal(entt::registry& reg, entt::entity entity, DecalEffect effect) {
  if (!reg.valid(entity)) {
    return;
  }

  effect.simulation_start=decal_time(reg);
  auto& decals = reg.get_or_emplace<CombatantDecals>(entity);
  decals.effects.push_back(std::move(effect));
}

struct ActiveGlow {
  fl::presentation::RgbColor color;
  seerin::uWu expires_at{};
};

struct StatusTint {
  std::optional<fl::presentation::RgbColor> body_color;
  std::optional<fl::presentation::RgbColor> hp_bar_color;
  std::optional<fl::presentation::RgbColor> background_color;
};

struct BaseVisual {
  std::optional<fl::presentation::RgbColor> body_color;
};

struct DeadVisual {
  fl::presentation::RgbColor color;
};

} // namespace fl::ecs::components
