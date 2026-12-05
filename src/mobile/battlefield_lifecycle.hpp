#pragma once

#include "battlefield_roster.hpp"
#include "fl/ecs/components/fled_encounter.hpp"
#include "fl/presentation/session_context.hpp"

#include <variant>
#include <vector>

namespace fl::mobile {
// A single queue keeps the order of membership, loadout and combat facts even
// when several beats finish before presentation resumes. Only scene entry reads
// initial membership. All subsequent mutations carry the affected handles.
class BattlefieldLifecycle {
  struct Spawn { ModelAssignment model; std::uint64_t beat; };
  struct Remove { entt::entity entity; };
  struct EncounterStarted { std::string_view arena; };
  struct EncounterEnded { std::uint64_t beat; };
  struct Equip {
    entt::entity entity;
    fl::loot::EquipmentSlot slot;
    EquipmentAppearance appearance;
  };
  using Notice = std::variant<Spawn, Remove, EncounterStarted, EncounterEnded, Equip,
                              fl::presentation::StampedCombatVisualEvent>;
  std::vector<Notice> pending_;

  template<class Event>
  using PartySubscription = fl::events::PartyBus::Subscription<Event>;
  PartySubscription<fl::events::MemberJoined> joined_;
  PartySubscription<fl::events::RosterTransferCommitted> transferred_;
  PartySubscription<fl::events::PartyCombatStarted> started_;
  PartySubscription<fl::events::PartyLeftCombat> left_;
  PartySubscription<fl::events::EquipmentEquipped> equipped_;
  fl::events::RaidBus::Subscription<fl::events::RaidStarted> raid_;
  fl::presentation::CombatVisualBus::Subscription<fl::presentation::StampedCombatVisualEvent> visual_;

  void spawn(const entt::registry& registry, entt::entity entity, bool hostile, std::uint64_t beat) {
    using namespace fl::ecs::components;
    if (!registry.valid(entity) || (hostile && registry.all_of<FledEncounter>(entity))) return;
    const auto* stats = registry.try_get<Stats>(entity);
    if (!stats) return;
    const auto* identity = registry.try_get<MonsterIdentity>(entity);
    pending_.emplace_back(Spawn{{entity, hostile, stats->is_alive(), registry.all_of<Freeze>(entity),
        identity ? std::optional{identity->kind} : std::nullopt,
        hostile ? EquipmentAppearance{} : equipment_appearance(registry, entity)}, beat});
  }

  void start_encounter(const entt::registry& registry, std::span<const entt::entity> enemies,
                       std::string_view arena, std::uint64_t beat) {
    pending_.emplace_back(EncounterStarted{arena});
    for (auto entity : enemies) spawn(registry, entity, true, beat);
  }

public:
  BattlefieldLifecycle() = default;
  BattlefieldLifecycle(const BattlefieldLifecycle&) = delete;
  BattlefieldLifecycle& operator=(const BattlefieldLifecycle&) = delete;

  void close() {
    joined_.reset();
    transferred_.reset();
    started_.reset();
    left_.reset();
    equipped_.reset();
    raid_.reset();
    visual_.reset();
    pending_.clear();
  }

  void open(const fl::presentation::SessionContext& session, std::size_t index) {
    close();
    using namespace fl::events;
    const auto& parties = session.account.account_data().parties();
    if (index >= parties.size()) return;
    const auto& party = parties[index];
    const auto& registry = session.account.reg();
    const auto& clock = session.clock;
    const auto party_id = party.party_id();
    const auto events = session.party_events(index).outcomes;
    joined_ = events.subscribe<MemberJoined>([this, &registry, &clock](const auto& event) {
      spawn(registry, event.member, false, clock.elapsed_beats());
    });
    transferred_ = events.subscribe<RosterTransferCommitted>(
        [this, &registry, &clock, party_id](const auto& event) {
          if (event.source_party == party_id) pending_.emplace_back(Remove{event.member});
          if (event.destination_party == party_id)
            spawn(registry, event.member, false, clock.elapsed_beats());
        });
    started_ = events.subscribe<PartyCombatStarted>([this, &registry, &clock](const auto& event) {
      start_encounter(registry, event.enemies, event.arena, clock.elapsed_beats());
    });
    left_ = events.subscribe<PartyLeftCombat>([this, &clock](const auto&) {
      pending_.emplace_back(EncounterEnded{clock.elapsed_beats()});
    });
    equipped_ = events.subscribe<EquipmentEquipped>([this, &registry](const auto& event) {
      pending_.emplace_back(Equip{event.member, event.slot, equipment_appearance(registry, event.member)});
    });
    raid_ = session.raid_outcomes.subscribe<RaidStarted>([this, &registry, &clock](const auto& event) {
      start_encounter(registry, event.enemies, event.arena, clock.elapsed_beats());
    });
    visual_ = session.combat_visuals.subscribe<fl::presentation::StampedCombatVisualEvent>(
        [this](const auto& event) { pending_.emplace_back(event); });

    // Session or screen selection is an explicit scene entry. Load the current
    // participants once, including a raid already active before scene entry.
    for (const auto& member : party.members())
      spawn(registry, member.member_id(), false, clock.elapsed_beats());
    if (party.has_encounter()) {
      const auto& encounter = party.encounter_data();
      start_encounter(registry, encounter.attackers().members(), encounter.arena_id(), clock.elapsed_beats());
    }
  }

  template<class Models> void apply(Models& models) {
    for (const auto& notice : pending_) {
      std::visit([&](const auto& event) {
        using Event = std::decay_t<decltype(event)>;
        if constexpr (std::is_same_v<Event, Spawn>) models.assign(event.model, event.beat);
        else if constexpr (std::is_same_v<Event, Remove>) models.remove(event.entity);
        else if constexpr (std::is_same_v<Event, EncounterStarted>) models.begin_encounter(event.arena);
        else if constexpr (std::is_same_v<Event, EncounterEnded>) models.end_encounter(event.beat);
        else if constexpr (std::is_same_v<Event, Equip>) models.update_equipment(event.entity, event.slot, event.appearance);
        else models.receive(event);
      }, notice);
    }
    pending_.clear();
  }
};
}
