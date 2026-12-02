#pragma once

#include <algorithm>
#include <chrono>
#include <memory>
#include <optional>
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

struct DecalEffect {
  using Clock = std::chrono::steady_clock;

  seerin::uWu expires_at{};
  Clock::time_point started_at{};
  std::chrono::milliseconds duration{1000};
  fl::presentation::DecalAnimationKind animation_kind{
      fl::presentation::DecalAnimationKind::FlameWave};
  fl::presentation::DecalConfig config{};
  int extra_height = 0;
  std::optional<seerin::uWu> simulation_start;

  DecalEffect() = default;

  DecalEffect(seerin::uWu expires, Clock::time_point started,
              std::chrono::milliseconds effect_duration,
              fl::presentation::DecalAnimationKind kind =
                  fl::presentation::DecalAnimationKind::FlameWave,
              fl::presentation::DecalConfig effect_config = {}, int overscan_lines = 0)
      : expires_at(expires), started_at(started), duration(effect_duration), animation_kind(kind),
        config(std::move(effect_config)), extra_height(overscan_lines) {}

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
    return ticks<=0 || now.v-simulation_start.value_or(seerin::uWu{}).v>=ticks;
  }

  [[nodiscard]] float simulation_progress(seerin::uWu now) const noexcept {
    const auto ticks=duration.count()*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC/1000;
    if(ticks<=0) return 1.0F;
    const auto elapsed=now.v-simulation_start.value_or(seerin::uWu{}).v;
    return std::clamp(static_cast<float>(elapsed)/static_cast<float>(ticks),0.0F,1.0F);
  }

  [[nodiscard]] float simulation_loop_progress(seerin::uWu now) const noexcept {
    const auto ticks=duration.count()*seerin::UWU_PER_BEAT.v*seerin::BEATS_PER_SEC/1000;
    if(ticks<=0) return 0.0F;
    const auto elapsed=now.v-simulation_start.value_or(seerin::uWu{}).v;
    return static_cast<float>((elapsed%ticks+ticks)%ticks)/static_cast<float>(ticks);
  }

  [[nodiscard]] float progress_at(Clock::time_point now) const noexcept {
    if (duration.count() <= 0) {
      return 1.0F;
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - started_at);
    const auto progress =
        static_cast<float>(elapsed.count()) / static_cast<float>(duration.count());
    return std::clamp(progress, 0.0F, 1.0F);
  }

  [[nodiscard]] float loop_progress_at(Clock::time_point now) const noexcept {
    if (duration.count() <= 0) {
      return 0.0F;
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - started_at);
    const auto duration_count = duration.count();
    const auto elapsed_count = elapsed.count();
    const auto looped = ((elapsed_count % duration_count) + duration_count) % duration_count;
    return static_cast<float>(looped) / static_cast<float>(duration_count);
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
  using Clock = DecalEffect::Clock;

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
