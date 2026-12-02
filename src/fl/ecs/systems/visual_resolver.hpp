#pragma once

#include <optional>

#include <entt/entity/registry.hpp>
#include "fl/presentation/rgb_color.hpp"

#include "sr/uWu.hpp"

namespace fl::ecs::systems {

class VisualResolver {
public:
  static void resolve(entt::registry& reg, seerin::uWu now);
  static void resolve_entity(entt::registry& reg, entt::entity entity, seerin::uWu now);

  static std::optional<fl::presentation::RgbColor> resolve_body_color(entt::registry& reg, entt::entity entity,
                                                        seerin::uWu now);

  static std::optional<fl::presentation::RgbColor> resolve_hp_bar_color(entt::registry& reg, entt::entity entity,
                                                          seerin::uWu now);

  static std::optional<fl::presentation::RgbColor> resolve_background_color(entt::registry& reg,
                                                              entt::entity entity, seerin::uWu now);
};

} // namespace fl::ecs::systems
