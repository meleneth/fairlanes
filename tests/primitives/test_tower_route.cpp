#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/generated/floor_content.hpp"
#include "fl/grand_central.hpp"
#include "fl/monsters/monster_kind.hpp"
#include "fl/primitives/encounter_builder.hpp"
#include "fl/primitives/tower_balance.hpp"

namespace {

void clear_selected_tower_floor(fl::context::PartyCtx ctx) {
  auto& party = ctx.party_data();
  const auto route = party.tower_route();
  REQUIRE(route.has_value());
  party.begin_tower_encounter();
  auto& fight = fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                                 fl::primitives::EncounterBuilder::TowerFloor{
                                                     std::string(route->biome_id), route->floor}}
                    .thump_it_out();
  for (const auto enemy : fight.attackers().members())
    ctx.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
  party.leave_combat();
}

} // namespace

TEST_CASE("Tower selection accepts an unlocked floor and rejects a locked floor",
          "[tower][route]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  REQUIRE_FALSE(party.select_tower("origin_woodland_tower", 2));
  REQUIRE_FALSE(party.tower_route().has_value());
  REQUIRE(party.select_tower("origin_woodland_tower", 1));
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
  REQUIRE(party.select_tower("origin_woodland_tower", 1));
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE_FALSE(party.select_tower("origin_woodland_tower", 3));
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE(party.select_tower("origin_woodland_tower", 2));
  REQUIRE(party.tower_route()->floor == 2);
}

TEST_CASE("Tower wipe retries the selected floor after recovery and counts attempts",
          "[tower][retry][attempts]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  party.apply_recommended_farming_plan();
  REQUIRE(party.select_tower("origin_woodland_tower"));

  party.advance_beat();
  REQUIRE(party.has_encounter());
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE(party.tower_floor_attempts() == 1);

  for (const auto& member : party.members())
    ctx.reg().get<fl::ecs::components::Stats>(member.member_id()).hp_ = 0;
  party.party_bus().emit(fl::events::PartyEvent{fl::events::PartyWiped{}});
  REQUIRE(party.town_penalty_active());
  REQUIRE_FALSE(party.has_encounter());

  int beats = 0;
  while (party.tower_floor_attempts() < 2 &&
         beats < fl::primitives::PartyData::kTownPenaltyBeats + 10) {
    party.advance_beat();
    ++beats;
  }
  REQUIRE(beats >= fl::primitives::PartyData::kTownPenaltyBeats);
  REQUIRE(party.has_encounter());
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE(party.tower_floor_attempts() == 2);
}

TEST_CASE("Runtime tower maxima scale generated floor percentages", "[tower][balance][runtime]") {
  const fl::primitives::TowerBalance balance{
      .maximum_monster_level = 40, .maximum_monster_hp = 200, .maximum_monster_attack = 80};
  fl::GrandCentral game{1, 1, 1, true, true, std::nullopt, false, false, balance};
  auto ctx = game.account_context(0).party_context(0);
  auto& fight = fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                                 fl::primitives::EncounterBuilder::TowerFloor{
                                                     "origin_woodland_tower", 6}}
                    .thump_it_out();
  const auto enemy = fight.attackers().members().front();
  const auto& stats = ctx.reg().get<fl::ecs::components::Stats>(enemy);
  const auto& xp = ctx.reg().get<fl::ecs::components::TrackXP>(enemy);
  REQUIRE(stats.max_hp_ == 18);
  REQUIRE(stats.hp_ == 18);
  REQUIRE(stats.attack_ == 3);
  REQUIRE(xp.level_ == 3);
}

TEST_CASE("The first physical progression floors resolve to authored lineups",
          "[tower][content][physical-slice]") {
  using fl::monster::MonsterKind;
  const std::array woodland{
      std::vector{MonsterKind::FieldMouse},
      std::vector{MonsterKind::FieldMouse},
      std::vector{MonsterKind::FieldMouse, MonsterKind::FieldMouse},
      std::vector{MonsterKind::BumpkinHare},
      std::vector{MonsterKind::FieldMouse, MonsterKind::BumpkinHare},
      std::vector{MonsterKind::BarkSmack},
      std::vector{MonsterKind::AntlerStag},
      std::vector{MonsterKind::BarkSmack, MonsterKind::BarkSmack},
      std::vector{MonsterKind::FieldMouse, MonsterKind::BumpkinHare, MonsterKind::BarkSmack},
      std::vector{MonsterKind::AntlerStag, MonsterKind::BarkSmack, MonsterKind::BumpkinHare}};
  for (std::size_t index = 0; index < woodland.size(); ++index) {
    const auto* floor = fl::primitives::generated_content::floor_lineup(
        "origin_woodland_tower", static_cast<int>(index + 1));
    REQUIRE(floor != nullptr);
    REQUIRE(std::vector(floor->monsters.begin(),
                        floor->monsters.begin() +
                            static_cast<std::ptrdiff_t>(floor->monster_count)) == woodland[index]);
  }
  const auto* honey_badger =
      fl::primitives::generated_content::floor_lineup("origin_woodland_tower", 50);
  REQUIRE(honey_badger != nullptr);
  REQUIRE(honey_badger->monster_count == 1);
  REQUIRE(honey_badger->monsters.front() == MonsterKind::HoneyBadger);

  const std::array plains{std::vector{MonsterKind::PrairieMeerkat},
                          std::vector{MonsterKind::PrairieMeerkat, MonsterKind::GrassWolf},
                          std::vector{MonsterKind::PrairieMeerkat, MonsterKind::BristleBoar}};
  for (std::size_t index = 0; index < plains.size(); ++index) {
    const auto* floor = fl::primitives::generated_content::floor_lineup(
        "origin_plains_tower", static_cast<int>(index + 1));
    REQUIRE(floor != nullptr);
    REQUIRE(std::vector(floor->monsters.begin(),
                        floor->monsters.begin() +
                            static_cast<std::ptrdiff_t>(floor->monster_count)) == plains[index]);
  }
  const auto* cover = fl::primitives::generated_content::floor_lineup("origin_plains_tower", 3);
  REQUIRE(cover->cover.enabled());
  REQUIRE(cover->cover.protected_index == 0);
  REQUIRE(cover->cover.protector_index == 1);
  REQUIRE(cover->cover.release_skill == fl::skills::SkillId::BumperRush);
}

TEST_CASE("Every Origin biome resolves a nonempty encounter for all one hundred floors",
          "[tower][content][origin]") {
  for (const auto biome : fl::primitives::PartyData::kOriginBiomeIds) {
    for (int floor = 1; floor <= 100; ++floor) {
      const auto* lineup = fl::primitives::generated_content::floor_lineup(biome, floor);
      CAPTURE(biome, floor);
      REQUIRE(lineup != nullptr);
      REQUIRE(lineup->monster_count > 0);
    }
  }
}

TEST_CASE("Origin biomes unlock in order from each preceding floor nine",
          "[tower][progression][biomes]") {
  fl::GrandCentral game{1, 1, 5};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  std::vector<std::string> unlocked;
  fl::events::ScopedPartyListener unlock_sub{
      party.party_bus(), std::in_place_type<fl::events::BiomeUnlocked>,
      [&](const fl::events::BiomeUnlocked& event) { unlocked.push_back(event.biome_id); }};

  for (std::size_t biome_index = 0; biome_index < fl::primitives::PartyData::kOriginBiomeIds.size();
       ++biome_index) {
    const auto biome = fl::primitives::PartyData::kOriginBiomeIds[biome_index];
    REQUIRE(party.biome_unlocked(biome));
    REQUIRE(party.select_tower(biome));
    for (int floor = 1; floor <= 9; ++floor) {
      CAPTURE(biome, floor);
      REQUIRE(party.tower_route()->floor == floor);
      clear_selected_tower_floor(ctx);
    }
    if (biome_index + 1 < fl::primitives::PartyData::kOriginBiomeIds.size())
      REQUIRE(party.biome_unlocked(fl::primitives::PartyData::kOriginBiomeIds[biome_index + 1]));
  }

  REQUIRE(unlocked == std::vector<std::string>{"origin_plains_tower", "origin_murky_swamp_tower",
                                               "origin_caves_tower", "origin_desert_tower"});
}

TEST_CASE("Woodland floor nine unlocks Plains, whose first clear rewards the cape",
          "[tower][progression][reward]") {
  fl::GrandCentral game{1, 1, 5};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  party.replace_items({});
  REQUIRE(party.select_tower("origin_woodland_tower"));
  REQUIRE_FALSE(party.select_tower("origin_plains_tower"));
  int plains_unlock_events = 0;
  fl::events::ScopedPartyListener unlock_sub{party.party_bus(),
                                             std::in_place_type<fl::events::BiomeUnlocked>,
                                             [&](const fl::events::BiomeUnlocked& event) {
                                               REQUIRE(event.biome_id == "origin_plains_tower");
                                               ++plains_unlock_events;
                                             }};

  auto clear_current_floor = [&] {
    const auto route = party.tower_route();
    REQUIRE(route.has_value());
    const auto* lineup =
        fl::primitives::generated_content::floor_lineup(route->biome_id, route->floor);
    REQUIRE(lineup != nullptr);
    party.begin_tower_encounter();
    auto& fight =
        fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                         fl::primitives::EncounterBuilder::TowerFloor{
                                             std::string(route->biome_id), route->floor}}
            .thump_it_out();
    REQUIRE(fight.attackers().members().size() == lineup->monster_count);
    // Resolve the setup without waiting for combat; the victory and reward
    // event path is the same one used after production damage kills a lineup.
    for (auto enemy : fight.attackers().members())
      ctx.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
    party.leave_combat();
  };

  for (int floor = 1; floor <= 9; ++floor) {
    REQUIRE(party.tower_route()->floor == floor);
    clear_current_floor();
  }
  REQUIRE(party.latest_tower_floor("origin_woodland_tower") == 10);
  REQUIRE(party.highest_tower_floor_cleared("origin_woodland_tower") == 9);
  REQUIRE_FALSE(party.select_tower("origin_woodland_tower", 11));
  REQUIRE_FALSE(party.select_tower("origin_woodland_tower", 0));
  REQUIRE(party.select_tower("origin_woodland_tower", 1));
  REQUIRE(party.tower_route()->floor == 1);
  clear_current_floor();
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE(party.latest_tower_floor("origin_woodland_tower") == 10);
  REQUIRE(party.select_tower("origin_woodland_tower"));
  REQUIRE(party.plains_unlocked());
  REQUIRE(plains_unlock_events == 1);
  REQUIRE(party.tower_route()->floor == 10);
  REQUIRE(party.select_tower("origin_plains_tower"));
  REQUIRE(party.tower_route()->floor == 1);
  REQUIRE_FALSE(party.select_tower("origin_plains_tower", 2));
  clear_current_floor();
  REQUIRE(party.tower_route()->floor == 2);
  REQUIRE(party.highest_tower_floor_cleared("origin_plains_tower") == 1);
  const auto reward =
      std::find_if(party.items().begin(), party.items().end(), [&](entt::entity item) {
        const auto* gear = ctx.reg().try_get<fl::ecs::components::Equipment>(item);
        return gear && gear->unique_id() == "mossbound_cape";
      });
  REQUIRE(reward != party.items().end());
  const auto hero = party.members().front().member_id();
  party.party_bus().emit(fl::events::PartyEvent{
      fl::events::EquipmentEquipRequested{hero, fl::loot::EquipmentSlot::cape, *reward}});
  REQUIRE(fl::ecs::systems::effective_combat_stats(ctx.reg(), hero).armor >= 3);
  REQUIRE(party.select_tower("origin_woodland_tower"));
  REQUIRE(party.tower_route()->floor == 10);
  const auto* floor_ten = fl::primitives::generated_content::floor_lineup(
      party.tower_route()->biome_id, party.tower_route()->floor);
  REQUIRE(floor_ten != nullptr);
  REQUIRE(floor_ten->monsters.front() == fl::monster::MonsterKind::AntlerStag);
}

TEST_CASE("Seeded production beats can clear Woodland nine and take the Plains "
          "detour",
          "[tower][progression][combat]") {
  fl::GrandCentral game{1, 1, 5, false, false, 42};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  party.replace_items({});
  for (auto& member : party.members()) {
    const auto hero = member.member_id();
    auto& stats = ctx.reg().get<fl::ecs::components::Stats>(hero);
    stats.hp_ = stats.max_hp_ = 20;
    stats.attack_ = 2;
    stats.armor_ = 0;
    auto& party_member = ctx.reg().get<fl::ecs::components::PartyMember>(hero);
    party_member.closet().unequip_skill(fl::skills::SkillId::Observe);
    member.grimoire().learn(fl::skills::SkillId::Thump);
    REQUIRE(party_member.equip_known_skill(fl::skills::SkillId::Thump));
  }
  REQUIRE(party.select_tower("origin_woodland_tower"));
  game.innervate_event_system(false);
  int beats = 0;
  while (party.tower_route()->floor < 10 && beats < 20000) {
    game.advance_beat();
    ++beats;
  }
  REQUIRE(party.tower_route()->floor == 10);
  REQUIRE_FALSE(party.tower_choice_pending());
  REQUIRE(party.plains_unlocked());
  for (int wait = 0; wait < 12; ++wait) game.advance_beat();
  REQUIRE(party.has_encounter());
  REQUIRE(party.tower_route()->floor == 10);
  REQUIRE(party.select_tower("origin_plains_tower"));
  while (
      (party.tower_route()->biome_id != "origin_plains_tower" || party.tower_route()->floor < 2) &&
      beats < 30000) {
    game.advance_beat();
    ++beats;
  }
  REQUIRE(party.tower_route()->floor == 2);
  const auto reward =
      std::find_if(party.items().begin(), party.items().end(), [&](entt::entity item) {
        const auto* gear = ctx.reg().try_get<fl::ecs::components::Equipment>(item);
        return gear && gear->unique_id() == "mossbound_cape";
      });
  REQUIRE(reward != party.items().end());
  const auto hero = party.members().front().member_id();
  party.party_bus().emit(fl::events::PartyEvent{
      fl::events::EquipmentEquipRequested{hero, fl::loot::EquipmentSlot::cape, *reward}});
  REQUIRE(fl::ecs::systems::effective_combat_stats(ctx.reg(), hero).armor >= 3);
  REQUIRE(party.select_tower("origin_woodland_tower"));
  REQUIRE(party.tower_route()->floor == 11);
}

TEST_CASE("Tower destinations requested during combat commit at the boundary",
          "[tower][progression][boundary]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  REQUIRE(party.select_tower("origin_woodland_tower", 1));
  party.begin_tower_encounter();
  auto& first = fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                                 fl::primitives::EncounterBuilder::TowerFloor{
                                                     "origin_woodland_tower", 1}}
                    .thump_it_out();
  for (auto enemy : first.attackers().members())
    ctx.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
  party.leave_combat();
  REQUIRE(party.tower_route()->floor == 2);

  party.begin_tower_encounter();
  auto& fight = fl::primitives::EncounterBuilder{ctx, fl::primitives::EncounterMode::ChaosAttractor,
                                                 fl::primitives::EncounterBuilder::TowerFloor{
                                                     "origin_woodland_tower", 2}}
                    .thump_it_out();
  REQUIRE(party.select_tower("origin_woodland_tower", 1));
  REQUIRE(party.tower_route()->floor == 2);

  for (auto enemy : fight.attackers().members())
    ctx.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
  party.leave_combat();
  REQUIRE(party.tower_route()->floor == 1);
}

TEST_CASE("Frontier clears are exact once and floor one hundred completes without floor 101",
          "[tower][progression][completion][idempotency]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  REQUIRE(party.select_tower("origin_woodland_tower"));
  int clears = 0;
  int completions = 0;
  fl::events::ScopedPartyListener clear_sub{party.party_bus(),
                                            std::in_place_type<fl::events::TowerFloorCleared>,
                                            [&](const auto&) { ++clears; }};
  fl::events::ScopedPartyListener completion_sub{party.party_bus(),
                                                 std::in_place_type<fl::events::TowerCompleted>,
                                                 [&](const auto&) { ++completions; }};

  for (int floor = 1; floor <= 100; ++floor) {
    REQUIRE(party.tower_route()->floor == floor);
    clear_selected_tower_floor(ctx);
  }
  REQUIRE(party.highest_tower_floor_cleared("origin_woodland_tower") == 100);
  REQUIRE(party.latest_tower_floor("origin_woodland_tower") == 100);
  REQUIRE(party.tower_route()->floor == 100);
  REQUIRE(clears == 100);
  REQUIRE(completions == 1);

  // Completion waits for a new strategic request. Explicitly selecting 100
  // turns it into a farming floor and cannot repeat first-clear facts.
  REQUIRE(party.select_tower("origin_woodland_tower", 100));
  clear_selected_tower_floor(ctx);
  REQUIRE(party.tower_route()->floor == 100);
  REQUIRE(clears == 100);
  REQUIRE(completions == 1);
}

TEST_CASE("Cleared milestone farming never re-emits its floor-clear fact",
          "[tower][progression][farming][idempotency]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  REQUIRE(party.select_tower("origin_woodland_tower"));
  int floor_25_clears = 0;
  fl::events::ScopedPartyListener clear_sub{
      party.party_bus(), std::in_place_type<fl::events::TowerFloorCleared>, [&](const auto& event) {
        if (event.floor == 25) ++floor_25_clears;
      }};
  for (int floor = 1; floor <= 25; ++floor) clear_selected_tower_floor(ctx);
  REQUIRE(floor_25_clears == 1);
  REQUIRE(party.select_tower("origin_woodland_tower", 25));
  for (int repeat = 0; repeat < 3; ++repeat) clear_selected_tower_floor(ctx);
  REQUIRE(party.tower_route()->floor == 25);
  REQUIRE(floor_25_clears == 1);
}

TEST_CASE("Tower and biome progression remain independent when veterans change parties",
          "[tower][progression][party][transfer]") {
  fl::GrandCentral game{1, 2, 1};
  auto account_ctx = game.account_context(0);
  auto first_ctx = account_ctx.party_context(0);
  auto& first = first_ctx.party_data();
  auto& second = account_ctx.account_data().party(1);
  REQUIRE(first.select_tower("origin_woodland_tower"));
  for (int floor = 1; floor <= 9; ++floor) clear_selected_tower_floor(first_ctx);
  REQUIRE(first.plains_unlocked());
  REQUIRE_FALSE(second.plains_unlocked());
  REQUIRE(first.highest_tower_floor_cleared("origin_woodland_tower") == 9);
  REQUIRE(second.highest_tower_floor_cleared("origin_woodland_tower") == 0);

  const auto veteran = first.members().front().member_id();
  auto& xp = account_ctx.reg().get<fl::ecs::components::TrackXP>(veteran);
  const int retained_xp = xp.xp_;
  REQUIRE(account_ctx.account_data().request_roster_transfer(account_ctx, veteran, 1));
  REQUIRE(second.members().back().member_id() == veteran);
  REQUIRE(xp.xp_ == retained_xp);
  REQUIRE(second.highest_tower_floor_cleared("origin_woodland_tower") == 0);
  REQUIRE_FALSE(second.plains_unlocked());
}

TEST_CASE("Tower selection intent validates and resolves once", "[tower][events][architecture]") {
  fl::GrandCentral game{1, 1, 1};
  auto ctx = game.account_context(0).party_context(0);
  auto& party = ctx.party_data();
  std::vector<fl::events::TowerSelectionResolved> outcomes;
  auto listener = ctx.bus().subscribe<fl::events::TowerSelectionResolved>(
      [&](const auto& event) { outcomes.push_back(event); });
  const auto request = [&](int floor) {
    ctx.bus().emit(fl::events::PartyEvent{fl::events::TowerSelectionRequested{"origin_woodland_tower", floor}});
  };
  request(2);
  REQUIRE(outcomes.size() == 1);
  CHECK_FALSE(outcomes.back().accepted);
  CHECK_FALSE(party.tower_route().has_value());
  request(1);
  REQUIRE(outcomes.size() == 2);
  CHECK(outcomes.back().accepted);
  CHECK_FALSE(outcomes.back().queued);
  REQUIRE(party.tower_route().has_value());
  CHECK(party.tower_route()->floor == 1);
  party.advance_beat();
  REQUIRE(party.has_encounter());
  request(1);
  REQUIRE(outcomes.size() == 3);
  CHECK(outcomes.back().accepted);
  CHECK(outcomes.back().queued);
}
