#pragma once

#include <entt/entity/registry.hpp>
#include "fl/presentation/rgb_color.hpp"

#include "fl/ecs/components/visual_effects.hpp"

namespace fl::ecs::components {

struct ColorOverride {
  fl::presentation::RgbColor color;
};

inline void safe_add_color(entt::registry& reg, entt::entity e, fl::presentation::RgbColor c) {
  if (!reg.valid(e)) return;
  reg.emplace_or_replace<DamageFlash>(e, DamageFlash{c, seerin::uWu{}});
}

inline void safe_clear_color(entt::registry& reg, entt::entity e) {
  if (!reg.valid(e)) return;
  reg.remove<DamageFlash>(e);
}

} // namespace fl::ecs::components
