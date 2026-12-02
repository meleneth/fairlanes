#include <catch2/catch_test_macros.hpp>

#include <chrono>

#include <entt/entity/registry.hpp>
#include "fl/presentation/rgb_color.hpp"

#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/ecs/systems/visual_resolver.hpp"
#include "fl/presentation/palette.hpp"
#include "sr/uWu.hpp"

namespace {



} // namespace

TEST_CASE("VisualResolver expires transient visual effects", "[ecs][systems][visual]") {
  entt::registry reg;
  const auto entity = reg.create();

  reg.emplace<fl::ecs::components::DamageFlash>(
      entity, fl::ecs::components::DamageFlash{(fl::presentation::RgbColor{255, 0, 0}), seerin::uWu{10}});

  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{9});
  REQUIRE(reg.any_of<fl::ecs::components::DamageFlash>(entity));
  REQUIRE(reg.any_of<fl::ecs::components::ResolvedColorOverride>(entity));

  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{10});
  REQUIRE_FALSE(reg.any_of<fl::ecs::components::DamageFlash>(entity));
  REQUIRE_FALSE(reg.any_of<fl::ecs::components::ResolvedColorOverride>(entity));
}

TEST_CASE("VisualResolver expires decals at the exact simulation deadline", "[ecs][visuals]") {
  using namespace fl::ecs::components;
  entt::registry reg;
  const auto entity = reg.create();
  auto& clock = reg.ctx().emplace<DecalClock>();
  clock.now = seerin::uWu{8000};
  add_combatant_decal(reg, entity, DecalEffect{seerin::uWu{1000}, clock.now,
                                             std::chrono::milliseconds{1000}});
  const auto& effect = reg.get<CombatantDecals>(entity).effects.front();
  REQUIRE(effect.simulation_progress(clock.now) == 0.0F);
  clock.now += seerin::uWu{480};
  REQUIRE(effect.simulation_progress(clock.now) == 0.5F);
  for (int i = 0; i < 20; ++i) {
    fl::ecs::systems::VisualResolver::resolve_entity(reg, entity, seerin::uWu{1});
    REQUIRE(reg.any_of<CombatantDecals>(entity));
  }
  clock.now += seerin::uWu{479};
  fl::ecs::systems::VisualResolver::resolve_entity(reg, entity, seerin::uWu{2});
  REQUIRE(reg.any_of<CombatantDecals>(entity));
  clock.now += seerin::uWu{1};
  fl::ecs::systems::VisualResolver::resolve_entity(reg, entity, seerin::uWu{2});
  REQUIRE_FALSE(reg.any_of<CombatantDecals>(entity));
}

TEST_CASE("VisualResolver gives dead visuals precedence over effects", "[ecs][systems][visual]") {
  entt::registry reg;
  const auto entity = reg.create();

  auto& stats = reg.emplace<fl::ecs::components::Stats>(entity);
  stats.hp_ = 0;
  reg.emplace<fl::ecs::components::DamageFlash>(
      entity, fl::ecs::components::DamageFlash{(fl::presentation::RgbColor{255, 0, 0}), seerin::uWu{100}});
  reg.emplace<fl::ecs::components::StatusTint>(
      entity, fl::ecs::components::StatusTint{(fl::presentation::RgbColor{0, 255, 0}), (fl::presentation::RgbColor{255, 255, 0}),
                                              (fl::presentation::RgbColor{0, 0, 255})});
  reg.emplace<fl::ecs::components::ResolvedBackgroundColorOverride>(
      entity, fl::ecs::components::ResolvedBackgroundColorOverride{(fl::presentation::RgbColor{0, 0, 255})});

  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{1});

  REQUIRE(reg.get<fl::ecs::components::ResolvedColorOverride>(entity).color ==
          fl::presentation::color_at(6));
  REQUIRE_FALSE(reg.any_of<fl::ecs::components::ResolvedHPBarColorOverride>(entity));
  REQUIRE_FALSE(reg.any_of<fl::ecs::components::ResolvedBackgroundColorOverride>(entity));
}

TEST_CASE("VisualResolver resolves overlapping effects deterministically",
          "[ecs][systems][visual]") {
  entt::registry reg;
  const auto entity = reg.create();

  reg.emplace<fl::ecs::components::BaseVisual>(entity,
                                               fl::ecs::components::BaseVisual{(fl::presentation::RgbColor{0, 0, 255})});
  reg.emplace<fl::ecs::components::StatusTint>(
      entity, fl::ecs::components::StatusTint{(fl::presentation::RgbColor{0, 255, 0}), (fl::presentation::RgbColor{255, 255, 0})});
  reg.emplace<fl::ecs::components::ActiveGlow>(
      entity, fl::ecs::components::ActiveGlow{(fl::presentation::RgbColor{0, 255, 255}), seerin::uWu{100}});
  reg.emplace<fl::ecs::components::DamageFlash>(
      entity, fl::ecs::components::DamageFlash{(fl::presentation::RgbColor{255, 0, 0}), seerin::uWu{100}});

  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{1});

  REQUIRE(reg.get<fl::ecs::components::ResolvedColorOverride>(entity).color == (fl::presentation::RgbColor{255, 0, 0}));
  REQUIRE(reg.get<fl::ecs::components::ResolvedHPBarColorOverride>(entity).color ==
          (fl::presentation::RgbColor{255, 255, 0}));

  reg.get<fl::ecs::components::StatusTint>(entity).background_color = (fl::presentation::RgbColor{85, 85, 255});
  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{1});
  REQUIRE(reg.get<fl::ecs::components::ResolvedBackgroundColorOverride>(entity).color ==
          (fl::presentation::RgbColor{85, 85, 255}));

  reg.remove<fl::ecs::components::DamageFlash>(entity);
  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{2});
  REQUIRE(reg.get<fl::ecs::components::ResolvedColorOverride>(entity).color == (fl::presentation::RgbColor{0, 255, 255}));

  reg.remove<fl::ecs::components::ActiveGlow>(entity);
  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{3});
  REQUIRE(reg.get<fl::ecs::components::ResolvedColorOverride>(entity).color == (fl::presentation::RgbColor{0, 255, 0}));

  reg.remove<fl::ecs::components::StatusTint>(entity);
  fl::ecs::systems::VisualResolver::resolve(reg, seerin::uWu{4});
  REQUIRE(reg.get<fl::ecs::components::ResolvedColorOverride>(entity).color == (fl::presentation::RgbColor{0, 0, 255}));
}
