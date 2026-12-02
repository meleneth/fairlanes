#pragma once
#include <algorithm>
#include <deque>
#include <entt/entity/registry.hpp>
#include <memory>
#include <utility>
#include <vector>

#include "fl/context.hpp"
#include "fl/primitives/arena_identity.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/monsters/decision_rule.hpp"
#include "fl/primitives/team.hpp"
#include "fl/skills/skill.hpp"
#include "fl/targeting/possible_targets.hpp"
#include "sr/atb_bus.hpp"
#include "sr/atb_engine.hpp"

namespace fl::primitives {

struct EncounterData {
public:
  explicit EncounterData(fl::context::PartyCtx* party_ctx);
  EncounterData(entt::registry& reg, RandomHub& rng, fl::presentation::CombatLog& log,
                fl::events::PartyBus& bus, entt::entity owner,
                bool subscribe_to_party_ticks = true);
  fl::context::EncounterCtx& context() {
    return context_;
  }
  const fl::context::EncounterCtx& context() const {
    return context_;
  }

  EncounterData(EncounterData&&) = delete;
  EncounterData& operator=(EncounterData&&) = delete;

  EncounterData(const EncounterData&) = delete;
  EncounterData& operator=(const EncounterData&) = delete;

  // ---- accessors ----
  std::string_view arena_id() const noexcept { return arena_id_; }
  void select_arena(std::string_view biome);
  fl::primitives::Team& attackers() {
    return topo_.attackers_;
  }
  const fl::primitives::Team& attackers() const {
    return topo_.attackers_;
  }

  fl::primitives::Team& defenders() {
    return topo_.defenders_;
  }
  const fl::primitives::Team& defenders() const {
    return topo_.defenders_;
  }

  std::vector<entt::entity>& entities_to_cleanup() {
    return life_.entities_to_cleanup_;
  }

  const std::vector<entt::entity>& entities_to_cleanup() const {
    return life_.entities_to_cleanup_;
  }

  struct EnemyCombatantBus {
    entt::entity enemy{entt::null};
    fl::events::CombatantBus bus;
  };

  std::deque<EnemyCombatantBus>& enemy_combatant_buses() {
    return rt_.enemy_combatant_buses_;
  }
  const std::deque<EnemyCombatantBus>& enemy_combatant_buses() const {
    return rt_.enemy_combatant_buses_;
  }

  fl::events::CombatantBus& add_enemy_combatant_bus(entt::entity enemy);
  fl::events::CombatantBus& add_party_combatant_bus(entt::entity member);
  fl::events::CombatantBus& combatant_bus(entt::entity combatant);
  const fl::events::CombatantBus& combatant_bus(entt::entity combatant) const;
  fl::events::CombatantBus* enemy_combatant_bus(entt::entity enemy);
  const fl::events::CombatantBus* enemy_combatant_bus(entt::entity enemy) const;

  seerin::AtbEngine& atb_engine() noexcept {
    return rt_.atb_;
  }
  const seerin::AtbEngine& atb_engine() const noexcept {
    return rt_.atb_;
  }

  seerin::AtbInBus& atb_in() noexcept {
    return rt_.atb_.in();
  }
  const seerin::AtbInBus& atb_in() const noexcept {
    return rt_.atb_.in();
  }

  seerin::AtbOutBus& atb_out() noexcept {
    return rt_.atb_.out();
  }
  const seerin::AtbOutBus& atb_out() const noexcept {
    return rt_.atb_.out();
  }

  // ---- behavior ----
  bool has_alive_enemies() const;
  bool is_over() const;
  void finalize();
  bool is_raid() const noexcept {
    return raid_;
  }
  void mark_as_raid() noexcept {
    raid_ = true;
  }
  void clear_pending_events();
  void clear_active_turn_for(entt::entity id);
  void innervate_event_system();
  std::size_t pending_scheduled_events() const {
    return rt_.atb_.scheduler().pending();
  }

  seerin::uWu visual_time() const {
    return rt_.atb_.scheduler().now();
  }

  bool owns_entity(entt::entity e) const {
    return std::find(life_.entities_to_cleanup_.begin(), life_.entities_to_cleanup_.end(), e) !=
           life_.entities_to_cleanup_.end();
  }

  bool is_good_guy(entt::entity e) const {
    return !owns_entity(e);
  }
  bool is_bad_guy(entt::entity e) const {
    return owns_entity(e);
  }

  fl::targeting::PossibleTargets possible_targets() const {
    return {context_.reg(), attackers().members(), defenders().members()};
  }

  entt::entity target_random_alive_opposition(entt::entity actor) const;

  entt::entity target_for_skill(entt::entity attacker, fl::skills::SkillKey skill) const;
  fl::skills::SkillKey choose_skill(entt::entity attacker);
  std::optional<fl::monster::SkillDecision> choose_action(entt::entity attacker);

  void configure_projectile_cover(entt::entity protected_entity, entt::entity protector,
                                  fl::skills::SkillId release_skill);
  entt::entity resolve_skill_target(entt::entity attacker, entt::entity aimed_target,
                                    fl::skills::SkillKey skill);
  void release_projectile_cover(entt::entity actor, fl::skills::SkillKey skill);

private:
  struct Topology {
    Team attackers_;
    Team defenders_;
  } topo_;

  struct Runtime {
    seerin::AtbEngine atb_;
    std::deque<EnemyCombatantBus> enemy_combatant_buses_;
  } rt_;

  struct Wiring {
    struct CombatantWiring {
      fl::events::ScopedCombatantListener poison_apply_;
      fl::events::ScopedCombatantListener freeze_apply_;
      fl::events::ScopedCombatantListener freeze_started_;
      fl::events::ScopedCombatantListener freeze_ended_;
      fl::events::ScopedCombatantListener cast_started_;
      fl::events::ScopedCombatantListener cast_finished_;
      fl::events::ScopedCombatantListener visual_started_, visual_finished_, visual_selected_, visual_hit_, visual_death_;
    };

    fl::events::ScopedPartyListener party_beat_;
    std::deque<CombatantWiring> combatant_wiring_;
    std::vector<entt::entity> wired_combatants_;
    seerin::BecameActiveSub atb_active_;
  } wire_;

  struct Lifecycle {
    std::vector<entt::entity> entities_to_cleanup_;
  } life_;

  struct ProjectileCover {
    entt::entity protected_entity{entt::null};
    entt::entity protector{entt::null};
    fl::skills::SkillId release_skill{fl::skills::SkillId::Observe};
    bool active{true};
  };

  std::optional<ProjectileCover> projectile_cover_;
  std::vector<std::pair<entt::entity, fl::skills::SkillId>> used_skills_;

  void bind_combatant_bus(entt::entity combatant, fl::events::CombatantBus& combatant_bus);

  fl::context::EncounterCtx context_;
  bool raid_{false};
  std::string_view arena_id_{arena_ids[0][0]};
  std::size_t arena_draw_{};
  bool arena_selected_{};
};

} // namespace fl::primitives
