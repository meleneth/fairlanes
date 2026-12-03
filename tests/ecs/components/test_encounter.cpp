#include <catch2/catch_test_macros.hpp>

#include <array>
#include <optional>

#include "fl/context.hpp"
#include "fl/ecs/components/atb_charge.hpp"
#include "fl/ecs/components/casting_skill.hpp"
#include "fl/ecs/components/dire_bleed.hpp"
#include "fl/ecs/components/freeze.hpp"
#include "fl/ecs/components/monster_identity.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/poison.hpp"
#include "fl/ecs/components/skill_slots.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/ecs/systems/take_damage.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/grand_central.hpp"
#include "fl/presentation/palette.hpp"
#include "fl/monsters/monster_kind.hpp"
#include "fl/primitives/encounter_builder.hpp"
#include "fl/primitives/entity_builder.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/skills/skill_learning.hpp"
#include "fl/ecs/components/observing.hpp"
#include "fl/skills/skill_sequence.hpp"
#include "sr/atb_events.hpp"

namespace {

void tick_party(fl::context::PartyCtx& party_ctx, int beats) {
  for (int i = 0; i < beats; ++i) {
    party_ctx.bus().emit(fl::events::PartyEvent{fl::events::PartyTick{}});
  }
}

void learn_and_equip_observe(fl::context::PartyCtx& party_ctx, entt::entity member, int rank) {
  auto& party_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(member);
  const auto observe =
      fl::skills::SkillKey{fl::skills::SkillId::Observe, fl::skills::SkillRank::require(rank)};
  auto& grimoire = party_member.member_data().grimoire();
  if (!grimoire.knows(observe)) {
    REQUIRE(grimoire.learn(observe));
  }
  if (!party_member.closet().has_equipped_skill(observe)) {
    REQUIRE(party_member.equip_known_skill(observe));
  }
}

entt::entity add_honey_badger(fl::context::PartyCtx& party_ctx,
                              fl::primitives::EncounterData& encounter) {
  auto build_ctx = party_ctx.build_context();
  auto honey_badger = fl::primitives::EntityBuilder(build_ctx)
                          .monster(fl::monster::MonsterKind::HoneyBadger)
                          .build();
  encounter.attackers().members().push_back(honey_badger);
  encounter.entities_to_cleanup().push_back(honey_badger);
  encounter.add_enemy_combatant_bus(honey_badger);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{honey_badger}});
  return honey_badger;
}

entt::entity find_dire_bleed_target(fl::context::PartyCtx& party_ctx) {
  for (const auto& member : party_ctx.party_data().members()) {
    if (party_ctx.reg().all_of<fl::ecs::components::DireBleed>(member.member_id())) {
      return member.member_id();
    }
  }

  return entt::null;
}

entt::entity find_poison_target(fl::context::PartyCtx& party_ctx) {
  for (const auto& member : party_ctx.party_data().members()) {
    if (party_ctx.reg().all_of<fl::ecs::components::Poison>(member.member_id())) {
      return member.member_id();
    }
  }

  return entt::null;
}

} // namespace

TEST_CASE("EncounterBuilder::thump_it_out returns the created EncounterData",
          "[encounter][builder]") {
  fl::GrandCentral gc{1, 1, 3};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);

  auto& encounter = builder.thump_it_out();

  REQUIRE(&encounter == &party_ctx.party_data().encounter_data());
}

TEST_CASE("EncounterBuilder::thump_it_out enrolls party members as defenders",
          "[encounter][builder]") {
  fl::GrandCentral gc{1, 1, 3};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);

  auto& encounter = builder.thump_it_out();

  REQUIRE(encounter.defenders().members().size() == 3);
}

TEST_CASE("Skill sequencing publishes casting state until the turn finishes",
          "[encounter][skills][casting][events]") {
  fl::GrandCentral gc{1, 1, 1};
  auto party_ctx = gc.account_context(0).party_context(0);
  auto& encounter = fl::primitives::EncounterBuilder{party_ctx}.thump_it_out();
  const auto caster = encounter.defenders().members().front();
  const auto target = encounter.attackers().members().front();
  bool finished = false;
  fl::skills::SkillSequencer sequencer{encounter.context(), encounter.atb_engine().scheduler(),
                                       [&finished](entt::entity) { finished = true; }};

  sequencer.schedule(caster, target, fl::skills::SkillId::Thump);

  const auto* casting = party_ctx.reg().try_get<fl::ecs::components::CastingSkill>(caster);
  REQUIRE(casting != nullptr);
  REQUIRE(casting->skill == fl::skills::SkillId::Thump);
  REQUIRE_FALSE(finished);

  tick_party(party_ctx, 30);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::CastingSkill>(caster));
  REQUIRE_FALSE(finished);

  tick_party(party_ctx, 1);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::CastingSkill>(caster));
  REQUIRE(finished);
}

TEST_CASE("EncounterBuilder::thump_it_out adds a full enemy party", "[encounter][builder]") {
  fl::GrandCentral gc{1, 1, 3};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);

  auto& encounter = builder.thump_it_out();

  REQUIRE(encounter.attackers().members().size() ==
          fl::primitives::EncounterBuilder::kChaosEnemyPartySize);
  REQUIRE(encounter.entities_to_cleanup().size() ==
          fl::primitives::EncounterBuilder::kChaosEnemyPartySize);

  for (auto attacker : encounter.attackers().members()) {
    REQUIRE(encounter.owns_entity(attacker));
  }
}

TEST_CASE("TakeDamage emits PlayerDied when a party member dies", "[encounter][events][death]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);
  auto& encounter = builder.thump_it_out();

  const auto attacker = encounter.attackers().members().front();
  const auto defender = encounter.defenders().members().front();

  bool saw_player_died = false;
  entt::entity seen_player = entt::null;
  entt::entity seen_killer = entt::null;

  (void)party_ctx.party_data().encounter_data().combatant_bus(defender).on<fl::events::PlayerDied>(
      [&](const fl::events::PlayerDied& ev) {
        saw_player_died = true;
        seen_player = ev.player;
        seen_killer = ev.killer;
      });

  auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, attacker, defender);
  attack_ctx.damage().physical = 9999;
  fl::ecs::systems::TakeDamage::commit(attack_ctx);

  REQUIRE(saw_player_died);
  REQUIRE(seen_player == defender);
  REQUIRE(seen_killer == attacker);
}

TEST_CASE("TakeDamage requests loot when a player defender kills an enemy",
          "[encounter][events][loot]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);
  auto& encounter = builder.thump_it_out();

  const auto attacker = encounter.defenders().members().front();
  const auto defender = encounter.attackers().members().front();

  bool saw_loot_drop = false;
  entt::entity seen_source = entt::null;
  entt::entity seen_party = entt::null;

  (void)party_ctx.party_data().party_bus().on<fl::events::LootDropRequested>(
      [&](const fl::events::LootDropRequested& ev) {
        saw_loot_drop = true;
        seen_source = ev.source;
        seen_party = ev.party;
      });

  auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, attacker, defender);
  attack_ctx.damage().physical = 9999;
  fl::ecs::systems::TakeDamage::commit(attack_ctx);

  REQUIRE(saw_loot_drop);
  REQUIRE(seen_source == defender);
  REQUIRE(seen_party == party_ctx.self());
}

TEST_CASE("TakeDamage emits PartyWiped when the final party member dies",
          "[encounter][events][death]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);
  auto& encounter = builder.thump_it_out();

  const auto attacker = encounter.attackers().members().front();
  const auto defender = encounter.defenders().members().front();

  bool saw_party_wiped = false;

  (void)party_ctx.party_data().party_bus().on<fl::events::PartyWiped>(
      [&](const fl::events::PartyWiped&) { saw_party_wiped = true; });

  auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, attacker, defender);
  attack_ctx.damage().physical = 9999;
  fl::ecs::systems::TakeDamage::commit(attack_ctx);

  REQUIRE(saw_party_wiped);
}

TEST_CASE("TakeDamage marks dead player state and clears pending encounter events",
          "[encounter][events][death]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);

  fl::primitives::EncounterBuilder builder(party_ctx);
  auto& encounter = builder.thump_it_out();

  const auto attacker = encounter.attackers().members().front();
  const auto defender = encounter.defenders().members().front();

  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      attacker,
  }});
  REQUIRE(encounter.pending_scheduled_events() > 0);

  auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, attacker, defender);
  attack_ctx.damage().physical = 9999;
  fl::ecs::systems::TakeDamage::commit(attack_ctx);

  REQUIRE(encounter.pending_scheduled_events() == 0);
  const auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  REQUIRE(stats.hp_ == 0);
}

TEST_CASE("Monster skill choice reads monster SkillSlots instead of MonsterIdentity",
          "[encounter][skills]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  party_ctx.reg().emplace_or_replace<fl::ecs::components::SkillSlots>(
      honey_badger, fl::ecs::components::SkillSlots::with_known(fl::skills::SkillId::Smack));

  REQUIRE(party_ctx.reg().get<fl::ecs::components::MonsterIdentity>(honey_badger).kind ==
          fl::monster::MonsterKind::HoneyBadger);
  REQUIRE(encounter.choose_skill(honey_badger) == fl::skills::SkillId::Smack);
}

TEST_CASE("Player skill choice reads equipped skills from the closet",
          "[encounter][skills][closet]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto member = party.members().front().member_id();

  auto& party_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(member);
  party_member.closet().skill_slots.fill(std::nullopt);
  REQUIRE(party_member.closet().equip_skill(fl::skills::SkillId::Thump));

  REQUIRE(encounter.choose_skill(member) == fl::skills::SkillId::Thump);
}

TEST_CASE("Party wipes across different parties do not crash and leave combat",
          "[encounter][events][death][multi_party]") {
  fl::GrandCentral gc{1, 5, 1};

  auto account_ctx = gc.account_context(0);

  for (std::size_t i = 0; i < account_ctx.account_data().parties().size(); ++i) {
    auto party_ctx = account_ctx.party_context(i);

    fl::primitives::EncounterBuilder builder(party_ctx);
    auto& encounter = builder.thump_it_out();

    const auto attacker = encounter.attackers().members().front();
    const auto defender = encounter.defenders().members().front();

    auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, attacker, defender);
    attack_ctx.damage().physical = 9999;
    fl::ecs::systems::TakeDamage::commit(attack_ctx);

    REQUIRE_FALSE(party_ctx.party_data().in_combat());

    const auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
    REQUIRE(stats.hp_ == 0);
    REQUIRE(party_ctx.party_data().town_penalty_active());
  }
}

TEST_CASE("Honey Badger Plate affinity scales Eviscerate's Dire Bleed",
          "[encounter][skills][bleed]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::MonsterIdentity>(honey_badger).kind ==
          fl::monster::MonsterKind::HoneyBadger);

  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;
  stats.armor_ = 50;

  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      honey_badger,
  }});
  tick_party(party_ctx, 24);

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::DireBleed>(defender).damage_per_tick == 12);

  tick_party(party_ctx, 35);
  REQUIRE(stats.hp_ == 100);

  tick_party(party_ctx, 1);
  REQUIRE(stats.hp_ == 88);
}

TEST_CASE("Dire Bleed bypasses Armor on a one-HP target",
          "[encounter][skills][bleed][damage][regression]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  const auto honey_badger = add_honey_badger(party_ctx, encounter);
  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 10;
  stats.hp_ = 1;
  stats.armor_ = 50;

  fl::skills::SkillSequencer sequencer{party_ctx, encounter.atb_engine().scheduler(),
                                       [](entt::entity) {}};
  sequencer.schedule(honey_badger, defender, fl::skills::SkillId::Eviscerate);
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  tick_party(party_ctx, 36);
  REQUIRE(stats.hp_ == 0);
}

TEST_CASE("Dire Bleed releases the active combatant when the effect is applied",
          "[encounter][skills][bleed][atb]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);

  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  encounter.atb_engine().active_combatant() = honey_badger;
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      honey_badger,
  }});

  tick_party(party_ctx, 23);
  REQUIRE(encounter.atb_engine().active_combatant() == honey_badger);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(defender));

  tick_party(party_ctx, 1);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(3));
  REQUIRE(stats.hp_ == 88);
}

TEST_CASE("Reapplied Dire Bleed refreshes its pending tick", "[encounter][skills][bleed]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);

  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  fl::skills::SkillSequencer sequencer{party_ctx, encounter.atb_engine().scheduler(),
                                       [](entt::entity) {}};

  sequencer.schedule(honey_badger, defender, fl::skills::SkillId::Eviscerate);
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  sequencer.schedule(honey_badger, defender, fl::skills::SkillId::Eviscerate);
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(3) - 1);
  REQUIRE(stats.hp_ == 100);

  tick_party(party_ctx, 1);
  REQUIRE(stats.hp_ == 88);
}

TEST_CASE("Dire Bleed is removed and pending target work is cleared on death",
          "[encounter][skills][bleed][death]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  for (const auto& member : party.members()) {
    encounter.defenders().members().push_back(member.member_id());
    encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{member.member_id()}});
  }

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      honey_badger,
  }});
  tick_party(party_ctx, 24);
  const auto defender = find_dire_bleed_target(party_ctx);
  REQUIRE(party_ctx.reg().valid(defender));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  auto attack_ctx = fl::context::AttackCtx::make_attack(party_ctx, honey_badger, defender);
  attack_ctx.damage().physical = 9999;
  fl::ecs::systems::TakeDamage::commit(attack_ctx);

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Stats>(defender).hp_ == 0);

  tick_party(party_ctx, 36);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Stats>(defender).hp_ == 0);
}

TEST_CASE("Dire Bleed is removed when the party leaves combat",
          "[encounter][skills][bleed][cleanup]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      honey_badger,
  }});
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::StatusTint>(defender));

  party.leave_combat();

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE_FALSE(party.in_combat());
}

TEST_CASE("Dire Bleed clears safely if the source is gone before a tick",
          "[encounter][skills][bleed][cleanup]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      honey_badger,
  }});
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  party_ctx.reg().destroy(honey_badger);
  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(5));

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("Poison applies flat damage every three seconds for its duration",
          "[encounter][skills][poison]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto build_ctx = party_ctx.build_context();
  auto source = fl::primitives::EntityBuilder(build_ctx)
                    .monster(fl::monster::MonsterKind::HoneyBadger)
                    .build();
  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::PoisonApplied{source, defender, 1, 27}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Poison>(defender));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).hp_bar_color ==
          fl::presentation::color_at(22));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Poison>(defender).damage_per_tick == 1);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Poison>(defender).ticks_remaining == 9);

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(1));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).hp_bar_color ==
          fl::presentation::color_at(20));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(1));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).hp_bar_color ==
          fl::presentation::color_at(22));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(1));
  REQUIRE(stats.hp_ == 99);
  REQUIRE(party_ctx.reg().any_of<fl::ecs::components::CombatantDecals>(defender));
  const auto& poison_tick_decals =
      party_ctx.reg().get<fl::ecs::components::CombatantDecals>(defender);
  REQUIRE(poison_tick_decals.effects.back().animation_kind ==
          fl::presentation::DecalAnimationKind::HitpointNumber);
  REQUIRE(poison_tick_decals.effects.back().config.color == fl::presentation::color_at(22));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Poison>(defender).ticks_remaining == 8);

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(5));
  REQUIRE(stats.hp_ == 98);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Poison>(defender).ticks_remaining == 7);

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(19));
  REQUIRE(stats.hp_ == 91);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Poison>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("Poison releases the active combatant when the effect is applied",
          "[encounter][skills][poison][atb]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto source = add_honey_badger(party_ctx, encounter);
  party_ctx.reg().emplace_or_replace<fl::ecs::components::SkillSlots>(
      source, fl::ecs::components::SkillSlots::with_known(fl::skills::SkillId::Poison));

  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  encounter.atb_engine().active_combatant() = source;
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      source,
  }});

  tick_party(party_ctx, 23);
  REQUIRE(encounter.atb_engine().active_combatant() == source);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Poison>(defender));

  tick_party(party_ctx, 1);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Poison>(defender));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(3));
  REQUIRE(stats.hp_ == 99);
}

TEST_CASE("Normal Poison and Cold Snap combat stays in the party log after a raid",
          "[encounter][skills][logging][context][raid]") {
  fl::GrandCentral gc{1, 1, 2};
  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& account = account_ctx.account_data();

  const std::array raid_enemies{fl::monster::MonsterKind::FieldMouse};
  REQUIRE(account.start_raid(account_ctx, raid_enemies));
  for (const auto enemy : account.raid()->encounter().attackers()) {
    gc.reg().get<fl::ecs::components::Stats>(enemy).hp_ = 0;
  }
  account.raid()->tick();
  REQUIRE_FALSE(account.in_raid());

  fl::primitives::EncounterBuilder builder{party_ctx};
  auto& encounter = builder.thump_it_out();

  const auto attacker = encounter.attackers().members().front();
  const auto target = encounter.defenders().members().front();
  REQUIRE(&encounter.context().log() == &party_ctx.log());
  REQUIRE(&encounter.context().log() != &account_ctx.log());

  const auto account_entries = account_ctx.log().size();
  auto party_entries = party_ctx.log().size();
  fl::skills::SkillSequencer sequencer{party_ctx, encounter.atb_engine().scheduler(),
                                       [](entt::entity) {}};

  sequencer.schedule(attacker, target, fl::skills::SkillId::Poison);
  tick_party(party_ctx, 24);
  REQUIRE(account_ctx.log().size() == account_entries);
  REQUIRE(party_ctx.log().size() > party_entries);

  party_entries = party_ctx.log().size();
  sequencer.schedule(attacker, target, fl::skills::SkillId::ColdSnap);
  tick_party(party_ctx, 24);
  REQUIRE(account_ctx.log().size() == account_entries);
  REQUIRE(party_ctx.log().size() > party_entries);
}

TEST_CASE("Poison is applied by event and clears when combat ends",
          "[encounter][skills][poison][cleanup]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto build_ctx = party_ctx.build_context();
  auto source = fl::primitives::EntityBuilder(build_ctx)
                    .monster(fl::monster::MonsterKind::HoneyBadger)
                    .build();
  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::PoisonApplied{source, defender, 1, 27}});

  REQUIRE(find_poison_target(party_ctx) == defender);

  party.leave_combat();

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Poison>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("Freeze applies a frozen background and expires after thirty seconds",
          "[encounter][skills][freeze]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto build_ctx = party_ctx.build_context();
  auto source = fl::primitives::EntityBuilder(build_ctx)
                    .monster(fl::monster::MonsterKind::HoneyBadger)
                    .build();
  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::Freeze>(defender).clear_after_beats ==
          fl::primitives::WorldClock::beats_from_seconds(30));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::StatusTint>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).background_color ==
          fl::presentation::color_at(28));

  tick_party(party_ctx, fl::primitives::WorldClock::kBeatsPerSecond / 4);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).background_color ==
          fl::presentation::color_at(16));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(29));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::StatusTint>(defender).background_color ==
          fl::presentation::color_at(16));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(1));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("Cold Snap releases the active combatant when freeze is applied",
          "[encounter][skills][freeze][atb]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto source = add_honey_badger(party_ctx, encounter);
  party_ctx.reg().emplace_or_replace<fl::ecs::components::SkillSlots>(
      source, fl::ecs::components::SkillSlots::with_known(fl::skills::SkillId::ColdSnap));

  encounter.atb_engine().active_combatant() = source;
  encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
      source,
  }});

  tick_party(party_ctx, 23);
  REQUIRE(encounter.atb_engine().active_combatant() == source);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));

  tick_party(party_ctx, 1);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));

  const auto frozen_charge = party_ctx.reg().get<fl::ecs::components::AtbCharge>(defender).charge;
  tick_party(party_ctx, 2);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::AtbCharge>(defender).charge == frozen_charge);
}

TEST_CASE("Freeze stops ATB accrual until it expires", "[encounter][skills][freeze][atb]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto build_ctx = party_ctx.build_context();
  auto source = fl::primitives::EntityBuilder(build_ctx)
                    .monster(fl::monster::MonsterKind::HoneyBadger)
                    .build();
  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});

  tick_party(party_ctx, 2);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::AtbCharge>(defender).charge == 0);

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(29));
  REQUIRE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));
  REQUIRE(party_ctx.reg().get<fl::ecs::components::AtbCharge>(defender).charge == 0);

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(1));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));

  tick_party(party_ctx, 1);
  REQUIRE(party_ctx.reg().get<fl::ecs::components::AtbCharge>(defender).charge > 0);
}

TEST_CASE("Second Freeze application shatters for half max HP",
          "[encounter][skills][freeze][shatter]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto source = add_honey_badger(party_ctx, encounter);
  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});
  REQUIRE(stats.hp_ == 100);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));

  party_ctx.party_data().encounter_data().combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});

  REQUIRE(stats.hp_ == 50);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("A physical tagged skill hit breaks active Freeze",
          "[encounter][skills][freeze][events]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  const auto source = add_honey_badger(party_ctx, encounter);
  encounter.combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));

  encounter.combatant_bus(defender).emit(fl::events::CombatantEvent{
      fl::events::SkillHitLanded{source, defender, fl::skills::SkillId::Thump, 3}});

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("A non-physical skill hit does not break active Freeze",
          "[encounter][skills][freeze][events]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  const auto source = add_honey_badger(party_ctx, encounter);
  encounter.combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));

  encounter.combatant_bus(defender).emit(fl::events::CombatantEvent{
      fl::events::SkillHitLanded{source, defender, fl::skills::SkillId::FlameStrike, 3}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("GrandCentral teardown clears lingering status listeners before party "
          "buses die",
          "[encounter][skills][status][lifetime]") {
  SECTION("dire bleed") {
    fl::GrandCentral gc{1, 1, 1};

    auto account_ctx = gc.account_context(0);
    auto party_ctx = account_ctx.party_context(0);
    auto& party = party_ctx.party_data();
    auto& encounter = party.create_encounter();

    const auto defender = party.members().front().member_id();
    encounter.defenders().members().push_back(defender);
    encounter.add_party_combatant_bus(defender);
    encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

    auto honey_badger = add_honey_badger(party_ctx, encounter);
    encounter.atb_out().emit(seerin::AtbOutEvent{seerin::BecameActive{
        honey_badger,
    }});
    tick_party(party_ctx, 24);

    REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));
  }

  SECTION("poison") {
    fl::GrandCentral gc{1, 1, 1};

    auto account_ctx = gc.account_context(0);
    auto party_ctx = account_ctx.party_context(0);
    auto& party = party_ctx.party_data();
    auto& encounter = party.create_encounter();

    const auto defender = party.members().front().member_id();
    encounter.defenders().members().push_back(defender);
    encounter.add_party_combatant_bus(defender);
    encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

    auto source = add_honey_badger(party_ctx, encounter);
    encounter.combatant_bus(defender).emit(
        fl::events::CombatantEvent{fl::events::PoisonApplied{source, defender, 1, 9}});

    REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Poison>(defender));
  }

  SECTION("freeze") {
    fl::GrandCentral gc{1, 1, 1};

    auto account_ctx = gc.account_context(0);
    auto party_ctx = account_ctx.party_context(0);
    auto& party = party_ctx.party_data();
    auto& encounter = party.create_encounter();

    const auto defender = party.members().front().member_id();
    encounter.defenders().members().push_back(defender);
    encounter.add_party_combatant_bus(defender);
    encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

    auto source = add_honey_badger(party_ctx, encounter);
    encounter.combatant_bus(defender).emit(
        fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 9}});

    REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));
  }
}

TEST_CASE("Observe can teach an eligible party member", "[encounter][skills][learning]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                     fl::skills::SkillId::Thump, 1));
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Thump));
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
}

TEST_CASE("Observe learns exact ranked skills without inferred lower ranks",
          "[encounter][skills][learning][rank]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();
  learn_and_equip_observe(party_ctx, observer, 8);

  const fl::skills::SkillKey thump_viii{fl::skills::SkillId::Thump,
                                        fl::skills::SkillRank::require(8)};
  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_viii, 1));

  REQUIRE(grimoire.knows(thump_viii));
  REQUIRE_FALSE(grimoire.knows(
      fl::skills::SkillKey{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(1)}));
  REQUIRE_FALSE(grimoire.knows(
      fl::skills::SkillKey{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(7)}));
}

TEST_CASE("Observe rank gates observed skill learning", "[encounter][skills][learning][rank]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();
  learn_and_equip_observe(party_ctx, observer, 5);

  const fl::skills::SkillKey thump_iv{fl::skills::SkillId::Thump,
                                      fl::skills::SkillRank::require(4)};
  const fl::skills::SkillKey thump_v{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(5)};
  const fl::skills::SkillKey thump_vi{fl::skills::SkillId::Thump,
                                      fl::skills::SkillRank::require(6)};
  const fl::skills::SkillKey thump_ix{fl::skills::SkillId::Thump,
                                      fl::skills::SkillRank::require(9)};

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_iv, 1));
  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_v, 1));
  REQUIRE_FALSE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_vi, 1));
  REQUIRE_FALSE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_ix, 1));

  REQUIRE(grimoire.knows(thump_iv));
  REQUIRE(grimoire.knows(thump_v));
  REQUIRE_FALSE(grimoire.knows(thump_vi));
  REQUIRE_FALSE(grimoire.knows(thump_ix));
}

TEST_CASE("Gated high-rank observation does not learn lower ranks",
          "[encounter][skills][learning][rank]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();

  const fl::skills::SkillKey thump_vi{fl::skills::SkillId::Thump,
                                      fl::skills::SkillRank::require(6)};
  REQUIRE_FALSE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user, thump_vi, 1));

  REQUIRE_FALSE(grimoire.knows(thump_vi));
  REQUIRE_FALSE(grimoire.knows(
      fl::skills::SkillKey{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(1)}));
  REQUIRE_FALSE(grimoire.knows(
      fl::skills::SkillKey{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(5)}));
}

TEST_CASE("No equipped Observe blocks observed skill learning",
          "[encounter][skills][learning][rank]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& party_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);
  party_member.closet().skill_slots.fill(std::nullopt);

  const auto thump_i = fl::skills::SkillKey{fl::skills::SkillId::Thump};
  REQUIRE(
      fl::skills::learn_observed_skill_result_with_roll(party_ctx, observer, user, thump_i, 1) ==
      fl::skills::LearnObservedSkillResult::NoObserveEquipped);
  REQUIRE_FALSE(members.back().grimoire().knows(thump_i));
}

TEST_CASE("Multiple equipped Observe ranks use the highest rank",
          "[encounter][skills][learning][rank]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  learn_and_equip_observe(party_ctx, observer, 3);
  learn_and_equip_observe(party_ctx, observer, 5);

  const fl::skills::SkillKey thump_v{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(5)};
  REQUIRE(
      fl::skills::learn_observed_skill_result_with_roll(party_ctx, observer, user, thump_v, 1) ==
      fl::skills::LearnObservedSkillResult::Learned);
  REQUIRE(members.back().grimoire().knows(thump_v));
}

TEST_CASE("Observe ranks progress one step at a time",
          "[encounter][skills][learning][rank][observe]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();

  const fl::skills::SkillKey observe_ii{fl::skills::SkillId::Observe,
                                        fl::skills::SkillRank::require(2)};
  REQUIRE(
      fl::skills::learn_observed_skill_result_with_roll(party_ctx, observer, user, observe_ii, 1) ==
      fl::skills::LearnObservedSkillResult::Learned);
  REQUIRE(grimoire.knows(observe_ii));
}

TEST_CASE("Observe progression blocks skipped ranks",
          "[encounter][skills][learning][rank][observe]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();

  const fl::skills::SkillKey observe_iii{fl::skills::SkillId::Observe,
                                         fl::skills::SkillRank::require(3)};
  REQUIRE(fl::skills::learn_observed_skill_result_with_roll(party_ctx, observer, user, observe_iii,
                                                            1) ==
          fl::skills::LearnObservedSkillResult::ObserveProgressionSkip);
  REQUIRE_FALSE(grimoire.knows(observe_iii));
}

TEST_CASE("Observe VIII cannot be learned directly from Observe V",
          "[encounter][skills][learning][rank][observe]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& grimoire = members.back().grimoire();
  learn_and_equip_observe(party_ctx, observer, 5);

  const fl::skills::SkillKey observe_viii{fl::skills::SkillId::Observe,
                                          fl::skills::SkillRank::require(8)};
  REQUIRE(fl::skills::learn_observed_skill_result_with_roll(party_ctx, observer, user, observe_viii,
                                                            1) ==
          fl::skills::LearnObservedSkillResult::ObserveProgressionSkip);
  REQUIRE_FALSE(grimoire.knows(observe_viii));
}

TEST_CASE("Player equipped skills are capped at five slots", "[encounter][skills][closet][rank]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& member_data = party_ctx.party_data().members().front();
  auto& party_member =
      party_ctx.reg().get<fl::ecs::components::PartyMember>(member_data.member_id());

  const std::array learned{
      fl::skills::SkillKey{fl::skills::SkillId::Thump},
      fl::skills::SkillKey{fl::skills::SkillId::Eviscerate},
      fl::skills::SkillKey{fl::skills::SkillId::Poison},
      fl::skills::SkillKey{fl::skills::SkillId::ColdSnap},
      fl::skills::SkillKey{fl::skills::SkillId::FlameStrike},
  };

  for (const auto skill : learned) {
    REQUIRE(member_data.grimoire().learn(skill));
  }

  REQUIRE(party_member.equip_known_skill(learned[0]));
  REQUIRE(party_member.equip_known_skill(learned[1]));
  REQUIRE(party_member.equip_known_skill(learned[2]));
  REQUIRE(party_member.equip_known_skill(learned[3]));
  REQUIRE_FALSE(party_member.closet().has_open_skill_slot());
  REQUIRE_FALSE(party_member.equip_known_skill(learned[4]));
  REQUIRE_FALSE(party_member.closet().has_equipped_skill(learned[4]));
}

TEST_CASE("Player can equip distinct ranks of the same known skill",
          "[encounter][skills][closet][rank]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();
  auto& member_data = party.members().front();
  const auto member = member_data.member_id();
  auto& party_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(member);

  party_member.closet().skill_slots.fill(std::nullopt);

  const fl::skills::SkillKey thump_iii{fl::skills::SkillId::Thump,
                                       fl::skills::SkillRank::require(3)};
  const fl::skills::SkillKey thump_v{fl::skills::SkillId::Thump, fl::skills::SkillRank::require(5)};

  REQUIRE(member_data.grimoire().learn(thump_iii));
  REQUIRE(member_data.grimoire().learn(thump_v));
  REQUIRE(party_member.equip_known_skill(thump_iii));
  REQUIRE(party_member.equip_known_skill(thump_v));

  REQUIRE(party_member.closet().has_equipped_skill(thump_iii));
  REQUIRE(party_member.closet().has_equipped_skill(thump_v));
  const auto chosen = encounter.choose_skill(member);
  REQUIRE((chosen == thump_iii || chosen == thump_v));
  REQUIRE(chosen != fl::skills::SkillKey{fl::skills::SkillId::Thump});
}

TEST_CASE("Observe itself is not learned by observation", "[encounter][skills][learning]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& members = party_ctx.party_data().members();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);
  observer_member.closet().skill_slots.fill(std::nullopt);

  REQUIRE_FALSE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                           fl::skills::SkillId::Observe, 1));
  REQUIRE_FALSE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Observe));
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Observe));
}

TEST_CASE("Skills learned this combat are rolled back on party wipe",
          "[encounter][skills][learning][wipe]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  auto& members = party.members();

  fl::primitives::EncounterBuilder builder(party_ctx);
  (void)builder.thump_it_out();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                     fl::skills::SkillId::Thump, 1));
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));

  for (const auto& member : members) {
    party_ctx.reg().get<fl::ecs::components::Stats>(member.member_id()).hp_ = 0;
  }

  const auto log_size_before_wipe = party.log().size();

  party.party_bus().emit(fl::events::PartyEvent{fl::events::PartyWiped{}});

  REQUIRE_FALSE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
  REQUIRE_FALSE(members.back().grimoire().knows(fl::skills::SkillId::Thump));
  REQUIRE(party.log().size() > log_size_before_wipe);
}

TEST_CASE("Returning to town rolls back provisional skills and restores Observe",
          "[encounter][skills][learning][town]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  auto& members = party.members();

  fl::primitives::EncounterBuilder builder(party_ctx);
  (void)builder.thump_it_out();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                     fl::skills::SkillId::Thump, 1));
  REQUIRE(members.back().grimoire().learn(fl::skills::SkillId::Flee));
  REQUIRE(observer_member.equip_known_skill(fl::skills::SkillId::Flee));
  REQUIRE_FALSE(party.drop_skill(observer, 0));
  REQUIRE(observer_member.closet().skill_slots[0] ==
          fl::skills::SkillKey{fl::skills::SkillId::Observe});
  int victory_count = 0;
  auto victory_sub =
      party.party_bus().subscribe<fl::events::PartyVictory>([&](const auto&) { ++victory_count; });

  party.party_bus().emit(fl::events::PartyEvent{fl::events::PartyReturnToTownRequested{}});

  REQUIRE_FALSE(party.has_encounter());
  REQUIRE(victory_count == 0);
  REQUIRE_FALSE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
  REQUIRE_FALSE(members.back().grimoire().knows(fl::skills::SkillId::Thump));
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Flee));
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Flee));
  REQUIRE(observer_member.closet().skill_slots[0] ==
          fl::skills::SkillKey{fl::skills::SkillId::Observe});
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Observe));
}

TEST_CASE("Skills learned this combat persist after successful combat exit",
          "[encounter][skills][learning][victory]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  auto& members = party.members();

  fl::primitives::EncounterBuilder builder(party_ctx);
  (void)builder.thump_it_out();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                     fl::skills::SkillId::Thump, 1));
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));

  party.leave_combat();

  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Thump));
}

TEST_CASE("Later combat wipe does not remove skill learned in prior victory",
          "[encounter][skills][learning][subscription-lifecycle]") {
  fl::GrandCentral gc{1, 1, 2};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  auto& members = party.members();

  fl::primitives::EncounterBuilder first_builder(party_ctx);
  (void)first_builder.thump_it_out();

  const auto user = members.front().member_id();
  const auto observer = members.back().member_id();
  party_ctx.reg().emplace<fl::ecs::components::Observing>(observer);
  auto& observer_member = party_ctx.reg().get<fl::ecs::components::PartyMember>(observer);

  REQUIRE(fl::skills::learn_observed_skill_with_roll(party_ctx, observer, user,
                                                     fl::skills::SkillId::Thump, 1));
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));

  party.leave_combat();
  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Thump));

  fl::primitives::EncounterBuilder second_builder(party_ctx);
  (void)second_builder.thump_it_out();

  for (const auto& member : members) {
    party_ctx.reg().get<fl::ecs::components::Stats>(member.member_id()).hp_ = 0;
  }

  party.party_bus().emit(fl::events::PartyEvent{fl::events::PartyWiped{}});

  REQUIRE(observer_member.closet().has_equipped_skill(fl::skills::SkillId::Thump));
  REQUIRE(members.back().grimoire().knows(fl::skills::SkillId::Thump));
}

TEST_CASE("Dire Bleed survives active-turn cleanup for the affected participant",
          "[encounter][skills][bleed][lifetime]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto honey_badger = add_honey_badger(party_ctx, encounter);
  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  fl::skills::SkillSequencer sequencer{party_ctx, encounter.atb_engine().scheduler(),
                                       [](entt::entity) {}};
  sequencer.schedule(honey_badger, defender, fl::skills::SkillId::Eviscerate);
  tick_party(party_ctx, 24);
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(defender));

  encounter.atb_engine().active_combatant() = defender;
  encounter.clear_active_turn_for(defender);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(3));
  REQUIRE(stats.hp_ == 88);
}

TEST_CASE("Poison survives active-turn cleanup for the affected participant",
          "[encounter][skills][poison][lifetime]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto source = add_honey_badger(party_ctx, encounter);
  auto& stats = party_ctx.reg().get<fl::ecs::components::Stats>(defender);
  stats.max_hp_ = 100;
  stats.hp_ = 100;

  encounter.combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::PoisonApplied{source, defender, 1, 27}});
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Poison>(defender));

  encounter.atb_engine().active_combatant() = defender;
  encounter.clear_active_turn_for(defender);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(3));
  REQUIRE(stats.hp_ == 99);
}

TEST_CASE("Freeze survives active-turn cleanup for the affected participant",
          "[encounter][skills][freeze][lifetime]") {
  fl::GrandCentral gc{1, 1, 1};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  const auto defender = party.members().front().member_id();
  encounter.defenders().members().push_back(defender);
  encounter.add_party_combatant_bus(defender);
  encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{defender}});

  auto build_ctx = party_ctx.build_context();
  auto source = fl::primitives::EntityBuilder(build_ctx)
                    .monster(fl::monster::MonsterKind::HoneyBadger)
                    .build();
  encounter.combatant_bus(defender).emit(
      fl::events::CombatantEvent{fl::events::FreezeApplied{source, defender, 30}});
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(defender));

  encounter.atb_engine().active_combatant() = defender;
  encounter.clear_active_turn_for(defender);
  REQUIRE(encounter.atb_engine().active_combatant() == entt::entity{});

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(30));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(defender));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(defender));
}

TEST_CASE("Status effects clear on party wipe and scheduled work does not leak",
          "[encounter][skills][status][lifetime][wipe]") {
  fl::GrandCentral gc{1, 1, 3};

  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();
  auto& encounter = party.create_encounter();

  for (const auto& member : party.members()) {
    encounter.defenders().members().push_back(member.member_id());
    encounter.add_party_combatant_bus(member.member_id());
    encounter.atb_in().emit(seerin::AtbInEvent{seerin::AddCombatant{member.member_id()}});
  }

  const auto bleed_target = party.members()[0].member_id();
  const auto poison_target = party.members()[1].member_id();
  const auto freeze_target = party.members()[2].member_id();
  auto source = add_honey_badger(party_ctx, encounter);

  auto& bleed_stats = party_ctx.reg().get<fl::ecs::components::Stats>(bleed_target);
  auto& poison_stats = party_ctx.reg().get<fl::ecs::components::Stats>(poison_target);
  bleed_stats.max_hp_ = 100;
  bleed_stats.hp_ = 100;
  poison_stats.max_hp_ = 100;
  poison_stats.hp_ = 100;

  fl::skills::SkillSequencer sequencer{party_ctx, encounter.atb_engine().scheduler(),
                                       [](entt::entity) {}};
  sequencer.schedule(source, bleed_target, fl::skills::SkillId::Eviscerate);
  tick_party(party_ctx, 24);
  encounter.combatant_bus(poison_target)
      .emit(fl::events::CombatantEvent{fl::events::PoisonApplied{source, poison_target, 1, 27}});
  encounter.combatant_bus(freeze_target)
      .emit(fl::events::CombatantEvent{fl::events::FreezeApplied{source, freeze_target, 30}});

  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::DireBleed>(bleed_target));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Poison>(poison_target));
  REQUIRE(party_ctx.reg().all_of<fl::ecs::components::Freeze>(freeze_target));

  party.party_bus().emit(fl::events::PartyEvent{fl::events::PartyWiped{}});

  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::DireBleed>(bleed_target));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Poison>(poison_target));
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::Freeze>(freeze_target));

  tick_party(party_ctx, fl::primitives::WorldClock::beats_from_seconds(5));
  REQUIRE(bleed_stats.hp_ == 100);
  REQUIRE(poison_stats.hp_ == 100);
  REQUIRE_FALSE(party_ctx.reg().any_of<fl::ecs::components::StatusTint>(freeze_target));
}
