#include <catch2/catch_test_macros.hpp>
#include <entt/entity/registry.hpp>

#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/grand_central.hpp"
#include "fl/primitives/encounter_builder.hpp"
#include "fl/widgets/ui_command_controller.hpp"

TEST_CASE("Tower command selects an unlocked floor and rejects a locked floor",
          "[tower][command]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  fl::widgets::UiCommandController commands{game.accounts(), game.game_log(), game.world_clock()};
  commands.handle("tower woodland 2");
  REQUIRE_FALSE(party.tower_route().has_value());
  commands.handle("tower woodland 1");
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE(party.highest_tower_floor_cleared("origin_woodland_tower") == 0);
  party.begin_tower_encounter();
  auto& fight = fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                                 fl::primitives::EncounterBuilder::TowerFloor{
                                                     "origin_woodland_tower", 1}}
                    .thump_it_out();
  for (auto enemy : fight.attackers().members())
    ctx.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
  party.leave_combat();
  REQUIRE(party.highest_tower_floor_cleared("origin_woodland_tower") == 1);
  commands.handle("tower woodland 1");
  REQUIRE(party.tower_route()->floor == 1);
  commands.handle("tower woodland 3");
  REQUIRE(party.tower_route()->floor == 1);
  commands.handle("tower woodland 2");
  REQUIRE(party.tower_route()->floor == 2);
}
