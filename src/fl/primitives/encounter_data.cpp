#include "fl/primitives/encounter_data.hpp"
#include "fl/ecs/components/observing.hpp"

#include <entt/entity/handle.hpp>
#include <fmt/format.h>

#include <optional>
#include <ranges>

#include "fl/assert.hpp"
#include "fl/context.hpp"
#include "fl/ecs/components/combat_status.hpp"
#include "fl/ecs/components/dire_bleed.hpp"
#include "fl/ecs/components/freeze.hpp"
#include "fl/ecs/components/monster_identity.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/poison.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/systems/casting_skill_system.hpp"
#include "fl/ecs/systems/combat_status_system.hpp"
#include "fl/ecs/systems/combat_resource_system.hpp"
#include "fl/ecs/systems/consumable_system.hpp"
#include "fl/ecs/systems/freeze_system.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/ecs/systems/poison_system.hpp"
#include "fl/generated/monster_content.hpp"
#include "fl/primitives/member_data.hpp"
#include "fl/primitives/random_hub.hpp"
#include "fl/skills/skill_definition.hpp"
#include "fl/skills/skill_selection.hpp"
#include "fl/skills/skill_sequence.hpp"
#include "fl/tracy_shim.hpp"
#include "fl/presentation/combat_log.hpp"
#include "fl/presentation/combat_visual_events.hpp"
#include "sr/atb_events.hpp"

namespace fl::primitives {
namespace {

bool has_cleansable_debuff(entt::registry& reg, entt::entity target) {
  using fl::ecs::components::CombatStatuses;
  using fl::ecs::components::DireBleed;
  using fl::ecs::components::Freeze;
  using fl::ecs::components::Poison;

  if (auto* statuses = reg.try_get<CombatStatuses>(target)) {
    const auto has_removable_negative = [](const auto& effect) {
      return effect.negative && effect.removable;
    };
    if (std::ranges::any_of(statuses->effects, has_removable_negative)) {
      return true;
    }
  }

  return reg.any_of<Poison, Freeze, DireBleed>(target);
}

entt::entity random_target(fl::targeting::TargetRange candidates, fl::primitives::RandomHub& rng) {
  auto random = rng.stream("encounter/team");
  auto selected = entt::entity{entt::null};
  int seen = 0;
  for (const auto candidate : candidates) {
    if (random.random_index(++seen) == 0) selected = candidate;
  }
  return selected;
}

} // namespace

void EncounterData::select_arena(std::string_view biome) {
  if(arena_selected_) return;
  arena_id_=arena_id_for(biome,arena_draw_);
  arena_selected_=true;
}

void EncounterData::innervate_event_system() {
  ZoneScopedN("EncounterData::innervate_event_system");
  wire_.atb_active_ =
      atb_out().subscribe<seerin::BecameActive>([this](const seerin::BecameActive& ev) {
        ZoneScopedN("EncounterData::BecameActive");
        const entt::entity attacker = ev.id;
        if (fl::ecs::systems::CombatStatusSystem::consume_stun_turn(context_, attacker)) {
          atb_in().emit(seerin::AtbInEvent{seerin::FinishedTurn{attacker}});
          return;
        }

        if (const auto potion =
                fl::ecs::systems::ConsumableSystem::choose_combat_potion(context_, attacker)) {
          if (fl::ecs::systems::ConsumableSystem::use_potion(context_, attacker, *potion)) {
            context_.reg().remove<fl::ecs::components::Observing>(attacker);
            atb_in().emit(seerin::AtbInEvent{seerin::FinishedTurn{attacker}});
            return;
          }
        }

        const auto decision = choose_action(attacker);
        const entt::entity target = decision ? decision->target : entt::null;

        if (target == entt::null) {
          context_.log().append_markup(fmt::format(
              "{} did nothing.", context_.reg().get<fl::ecs::components::Stats>(attacker).name_));

          atb_in().emit(seerin::AtbInEvent{seerin::FinishedTurn{attacker}});
          return;
        }

        combatant_bus(attacker).emit(fl::events::CombatantEvent{
            fl::events::SkillActionSelected{attacker, target, decision->skill}});

        fl::skills::SkillSequencer sequencer{
            context_, rt_.atb_.scheduler(), [this](entt::entity entity) {
              atb_in().emit(seerin::AtbInEvent{seerin::FinishedTurn{entity}});
            }};
        sequencer.schedule(attacker, target, decision->skill);
        TracyPlot("Encounter.PendingEvents", static_cast<double>(rt_.atb_.scheduler().pending()));
      });
}

fl::skills::SkillKey EncounterData::choose_skill(entt::entity attacker) {
  ZoneScopedN("EncounterData::choose_skill");
  return fl::skills::choose_skill(context_.reg(), context_.rng(), attacker);
}

std::optional<fl::skills::SkillKey> EncounterData::observation_action(entt::entity actor) {
  using fl::skills::SkillId;
  auto& reg = context_.reg();
  const auto* member = reg.try_get<fl::ecs::components::PartyMember>(actor);
  if (!member || reg.all_of<fl::ecs::components::Observing>(actor)) return std::nullopt;
  const auto observe = member->closet().skill_slots.front();
  if (!observe || observe->base != SkillId::Observe ||
      !fl::ecs::systems::CombatStatusSystem::can_use_skill(reg, actor, *observe))
    return std::nullopt;

  const auto has_used = [this](entt::entity source, SkillId skill) {
    return std::ranges::find(used_skills_, std::pair{source, skill}) != used_skills_.end();
  };
  if (has_used(actor, SkillId::Observe)) return std::nullopt;

  // Before a teacher spends a once-per-encounter action, give learners one
  // turn to enter the Observe stance. They resume their normal loadout after it.
  const auto& grimoire = member->member_data().grimoire();
  for (const auto enemy : possible_targets().EnemyPossibleTargets(actor)) {
    const auto* identity = reg.try_get<fl::ecs::components::MonsterIdentity>(enemy);
    if (!identity) continue;
    for (const auto& rule : fl::monster::generated_content::decision_rules(identity->kind)) {
      if (!rule.once_per_encounter || has_used(enemy, rule.skill) || grimoire.knows(rule.skill))
        continue;
      used_skills_.emplace_back(actor, SkillId::Observe);
      return observe;
    }
  }
  return std::nullopt;
}

std::optional<fl::monster::SkillDecision> EncounterData::choose_action(entt::entity actor) {
  if (const auto* monster = context_.reg().try_get<fl::ecs::components::MonsterIdentity>(actor)) {
    const auto rules = fl::monster::generated_content::decision_rules(monster->kind);
    if (!rules.empty()) {
      std::vector<fl::monster::DecisionRule> available_rules;
      available_rules.reserve(rules.size());
      for (const auto& rule : rules) {
        const bool already_used =
            std::ranges::find(used_skills_, std::pair{actor, rule.skill}) != used_skills_.end();
        if (!rule.once_per_encounter || !already_used) available_rules.push_back(rule);
      }
      auto allies = possible_targets().FriendlyPossibleTargets(actor);
      auto enemies = possible_targets().EnemyPossibleTargets(actor);
      auto random = context_.rng().stream("encounter/monster-rule", entt::to_integral(actor));
      auto decision =
          fl::monster::evaluate_rules(context_.reg(), actor, allies, enemies, available_rules,
                                      [&random] { return random.uniform_int<int>(1, 100); });
      if (decision) used_skills_.emplace_back(actor, decision->skill.base);
      return decision;
    }
  }
  if (const auto observe = observation_action(actor))
    return fl::monster::SkillDecision{*observe, actor};
  const auto skill = choose_skill(actor);
  return fl::monster::SkillDecision{skill, target_for_skill(actor, skill)};
}

void EncounterData::configure_projectile_cover(entt::entity protected_entity,
                                               entt::entity protector,
                                               fl::skills::SkillId release_skill) {
  projectile_cover_ = ProjectileCover{protected_entity, protector, release_skill, true};
}

entt::entity EncounterData::resolve_skill_target(entt::entity attacker, entt::entity aimed_target,
                                                 fl::skills::SkillKey skill) {
  if (!projectile_cover_ || !projectile_cover_->active ||
      aimed_target != projectile_cover_->protected_entity || !defenders().contains(attacker) ||
      !fl::skills::has_tag(skill, fl::skills::SkillTag::Physical) ||
      !fl::skills::has_tag(skill, fl::skills::SkillTag::Projectile) ||
      fl::skills::has_tag(skill, fl::skills::SkillTag::Group) ||
      fl::skills::has_tag(skill, fl::skills::SkillTag::Area)) {
    return aimed_target;
  }

  const auto protector = projectile_cover_->protector;
  const auto* stats = context_.reg().try_get<fl::ecs::components::Stats>(protector);
  if (stats == nullptr || !stats->is_alive()) {
    projectile_cover_->active = false;
    return aimed_target;
  }

  context_.log().append_markup(
      fmt::format("{} [warn](covers) {}; [ability]({}) is redirected.",
                  context_.log().name_tag_for(entt::handle{context_.reg(), protector}),
                  context_.log().name_tag_for(entt::handle{context_.reg(), aimed_target}),
                  fl::skills::display_name(skill)));
  return protector;
}

void EncounterData::release_projectile_cover(entt::entity actor, fl::skills::SkillKey skill) {
  if (!projectile_cover_ || !projectile_cover_->active || actor != projectile_cover_->protector ||
      skill.base != projectile_cover_->release_skill) {
    return;
  }
  projectile_cover_->active = false;
  context_.log().append_markup(
      fmt::format("{} charges out with [ability]({}); [warn](Cover opens).",
                  context_.log().name_tag_for(entt::handle{context_.reg(), actor}),
                  fl::skills::display_name(skill)));
}

entt::entity EncounterData::target_random_alive_opposition(entt::entity actor) {
  return random_target(possible_targets().EnemyPossibleTargets(actor), context_.rng());
}

entt::entity EncounterData::target_for_skill(entt::entity actor, fl::skills::SkillKey skill) {
  ZoneScopedN("EncounterData::target_for_skill");
  auto candidates = possible_targets();
  if (!context_.reg().valid(actor) ||
      (!attackers().contains(actor) && !defenders().contains(actor)))
    return entt::null;
  if (fl::skills::has_tag(skill, fl::skills::SkillTag::Self)) {
    for (auto candidate : candidates.FriendlyPossibleTargets(actor))
      if (candidate == actor) return actor;
    return entt::null;
  }
  if (fl::skills::definition(skill).consumes_status) {
    for (auto candidate : candidates.EnemyPossibleTargets(actor)) {
      if (fl::skills::target_meets_skill_requirements(context_.reg(), candidate, skill))
        return candidate;
    }
    return entt::null;
  }
  if (fl::skills::has_tag(skill, fl::skills::SkillTag::Healing)) {
    auto selected = entt::entity{entt::null};
    int lowest_hp = 0;
    for (auto candidate : candidates.FriendlyPossibleTargets(actor)) {
      const auto hp = context_.reg().get<fl::ecs::components::Stats>(candidate).hp_;
      if (selected == entt::null || hp < lowest_hp) {
        selected = candidate;
        lowest_hp = hp;
      }
    }
    return selected;
  }
  const bool cleanse = fl::skills::has_tag(skill, fl::skills::SkillTag::Cleanse);
  if (cleanse) {
    auto eligible =
        candidates.FriendlyPossibleTargets(actor) | std::views::filter([this](entt::entity target) {
          return has_cleansable_debuff(context_.reg(), target);
        });
    for (auto candidate : eligible) return candidate;
  }
  const bool friendly = cleanse || fl::skills::has_tag(skill, fl::skills::SkillTag::Heal) ||
                        fl::skills::has_tag(skill, fl::skills::SkillTag::Ally) ||
                        fl::skills::has_tag(skill, fl::skills::SkillTag::AllAllies) ||
                        fl::skills::has_tag(skill, fl::skills::SkillTag::Buff);
  return random_target(friendly ? candidates.FriendlyPossibleTargets(actor)
                                : candidates.EnemyPossibleTargets(actor),
                       context_.rng());
}

void EncounterData::finalize() {
  auto finish_casts = [this](const auto& team) {
    for (const auto combatant : team.members()) {
      if (context_.reg().valid(combatant)) {
        context_.reg().remove<fl::ecs::components::Observing>(combatant);
        fl::ecs::systems::CombatResourceSystem::finish_skill(context_.reg(), combatant);
        combatant_bus(combatant).emit(
            fl::events::CombatantEvent{fl::events::SkillCastFinished{combatant}});
      }
    }
  };
  finish_casts(attackers());
  finish_casts(defenders());

  // RaidData remains alive after resolution so the result screen can render.
  // Disconnect encounter-owned listeners now; otherwise its account-scoped
  // Poison/Freeze handlers remain attached to persistent member buses and also
  // observe attacks from the party's next ordinary encounter.
  wire_.atb_active_.reset();
  wire_.party_beat_.reset();
  wire_.combatant_wiring_.clear();
  wire_.wired_combatants_.clear();

  auto& reg = context_.reg();
  for (auto e_cleanup : life_.entities_to_cleanup_) {
    if (!reg.valid(e_cleanup)) continue;
    if (reg.all_of<fl::ecs::components::Stats>(e_cleanup))
      fl::presentation::record_combat_visual_event(reg, fl::presentation::CombatantRetiring{e_cleanup});
    reg.destroy(e_cleanup);
  }
}

void EncounterData::clear_pending_events() {
  rt_.atb_.clear_pending_events();
}

void EncounterData::clear_active_turn_for(entt::entity id) {
  ZoneScopedN("EncounterData::clear_active_turn_for");
  if (context_.reg().valid(id)) {
    fl::ecs::systems::CombatResourceSystem::finish_skill(context_.reg(), id);
    combatant_bus(id).emit(fl::events::CombatantEvent{fl::events::SkillCastFinished{id}});
  }
  rt_.atb_.clear_active_turn_for(id);
}

fl::events::CombatantBus& EncounterData::add_enemy_combatant_bus(entt::entity enemy) {
  if (auto* bus = enemy_combatant_bus(enemy)) {
    bind_combatant_bus(enemy, *bus);
    return *bus;
  }

  rt_.enemy_combatant_buses_.push_back(EnemyCombatantBus{.enemy = enemy, .bus = {}});
  auto& bus = rt_.enemy_combatant_buses_.back().bus;
  bind_combatant_bus(enemy, bus);
  return bus;
}

fl::events::CombatantBus& EncounterData::add_party_combatant_bus(entt::entity member) {
  auto& bus = combatant_bus(member);
  bind_combatant_bus(member, bus);
  return bus;
}

fl::events::CombatantBus& EncounterData::combatant_bus(entt::entity combatant) {
  if (auto* bus = enemy_combatant_bus(combatant)) {
    return *bus;
  }

  auto* member = context_.reg().try_get<fl::ecs::components::PartyMember>(combatant);
  if (member == nullptr) {
    fl::fail("combatant bus requested for an entity not enrolled as an enemy "
             "or party member");
  }
  return member->member_data().combatant_bus();
}

const fl::events::CombatantBus& EncounterData::combatant_bus(entt::entity combatant) const {
  if (auto* bus = enemy_combatant_bus(combatant)) {
    return *bus;
  }

  auto* member = context_.reg().try_get<fl::ecs::components::PartyMember>(combatant);
  if (member == nullptr) {
    fl::fail("combatant bus requested for an entity not enrolled as an enemy "
             "or party member");
  }
  return member->member_data().combatant_bus();
}

fl::events::CombatantBus* EncounterData::enemy_combatant_bus(entt::entity enemy) {
  auto it = std::find_if(rt_.enemy_combatant_buses_.begin(), rt_.enemy_combatant_buses_.end(),
                         [enemy](const EnemyCombatantBus& slot) { return slot.enemy == enemy; });
  if (it == rt_.enemy_combatant_buses_.end()) {
    return nullptr;
  }
  return &it->bus;
}

const fl::events::CombatantBus* EncounterData::enemy_combatant_bus(entt::entity enemy) const {
  auto it = std::find_if(rt_.enemy_combatant_buses_.begin(), rt_.enemy_combatant_buses_.end(),
                         [enemy](const EnemyCombatantBus& slot) { return slot.enemy == enemy; });
  if (it == rt_.enemy_combatant_buses_.end()) {
    return nullptr;
  }
  return &it->bus;
}

void EncounterData::bind_combatant_bus(entt::entity combatant,
                                       fl::events::CombatantBus& combatant_bus) {
  if (std::find(wire_.wired_combatants_.begin(), wire_.wired_combatants_.end(), combatant) !=
      wire_.wired_combatants_.end()) {
    return;
  }

  auto& wiring = wire_.combatant_wiring_.emplace_back();
  wiring.poison_apply_ = fl::ecs::systems::PoisonSystem::bind_apply_listener(
      context_, combatant_bus, rt_.atb_.scheduler());

  wiring.freeze_apply_ = fl::ecs::systems::FreezeSystem::bind_apply_listener(
      context_, combatant_bus, rt_.atb_.scheduler());

  wiring.cast_started_ =
      fl::ecs::systems::CastingSkillSystem::bind_started_listener(context_.reg(), combatant_bus);
  wiring.cast_finished_ =
      fl::ecs::systems::CastingSkillSystem::bind_finished_listener(context_.reg(), combatant_bus);

  const auto record=[this](const auto& event) {
    fl::presentation::record_combat_visual_event(context_.reg(),event);
  };
  wiring.visual_started_={combatant_bus,std::in_place_type<fl::events::SkillCastStarted>,record};
  wiring.visual_finished_={combatant_bus,std::in_place_type<fl::events::SkillCastFinished>,record};
  wiring.visual_hit_={combatant_bus,std::in_place_type<fl::events::SkillHitLanded>,record};

  wiring.freeze_started_ = fl::events::ScopedCombatantListener{
      combatant_bus, std::in_place_type<fl::events::FreezeStarted>,
      [this](const fl::events::FreezeStarted& ev) {
        atb_in().emit(seerin::AtbInEvent{seerin::Frozen{ev.target}});
        fl::presentation::record_combat_visual_event(context_.reg(), ev);
      }};

  wiring.freeze_ended_ = fl::events::ScopedCombatantListener{
      combatant_bus, std::in_place_type<fl::events::FreezeEnded>,
      [this](const fl::events::FreezeEnded& ev) {
        atb_in().emit(seerin::AtbInEvent{seerin::Thawed{ev.target}});
        fl::presentation::record_combat_visual_event(context_.reg(), ev);
      }};

  wire_.wired_combatants_.push_back(combatant);
}

bool EncounterData::has_alive_enemies() const {
  using fl::ecs::components::Stats;

  for (auto e : life_.entities_to_cleanup_) {
    if (!context_.reg().valid(e) || !context_.reg().all_of<Stats>(e)) {
      continue;
    }

    auto& enemy = context_.reg().get<Stats>(e);
    if (enemy.is_alive()) {
      return true;
    }
  }

  return false;
}

bool EncounterData::is_over() const {
  return !has_alive_enemies();
}

EncounterData::EncounterData(fl::context::PartyCtx* party_ctx)
    : EncounterData(party_ctx->reg(), party_ctx->rng(), party_ctx->log(), party_ctx->bus(),
                    party_ctx->self()) {}

EncounterData::EncounterData(entt::registry& reg, RandomHub& rng, fl::presentation::CombatLog& log,
                             fl::events::PartyBus& bus, entt::entity owner,
                             bool subscribe_to_party_ticks)
    : context_(reg, rng, log, bus, owner, *this) {
  auto arena_random=rng.stream("encounter/arena",static_cast<std::uint64_t>(owner));
  arena_draw_=static_cast<std::size_t>(arena_random.random_index(15));
  arena_id_=arena_id_for({},arena_draw_);
  rt_.atb_.bind_registry(context_.reg());

  rt_.atb_.set_can_charge_fn([this](entt::entity entity) {
    auto* stats = context_.reg().try_get<fl::ecs::components::Stats>(entity);
    return stats && stats->is_alive();
  });

  rt_.atb_.set_charge_rate_percent_fn([this](entt::entity entity) {
    return fl::ecs::systems::effective_combat_stats(context_.reg(), entity)
               .atb_charge_rate_percent +
           fl::ecs::systems::CombatStatusSystem::turn_tempo_modifier_percent(context_.reg(),
                                                                              entity);
  });

  if (subscribe_to_party_ticks)
    wire_.party_beat_ = fl::events::ScopedPartyListener{
        context_.bus(), std::in_place_type<fl::events::PartyTick>,
        [this](const fl::events::PartyTick&) { atb_in().emit(seerin::Beat{}); }};
}

} // namespace fl::primitives
