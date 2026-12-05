#pragma once

#include "battlefield_roster.hpp"
#include "inspection_details.hpp"
#include "fl/ecs/components/fled_encounter.hpp"
#include "fl/presentation/session_context.hpp"

#include <functional>
#include <variant>
#include <vector>

namespace fl::mobile {
// A single queue keeps the order of membership, loadout and combat facts even
// when several beats finish before presentation resumes. Only scene entry reads
// initial membership. All subsequent mutations carry the affected handles.
class BattlefieldLifecycle {
  using Stamp = fl::presentation::PresentationStamp;
  struct Spawn { ModelAssignment model; Stamp when; };
  struct Remove { entt::entity entity; };
  struct EncounterStarted { std::string_view arena; };
  struct EncounterEnded { Stamp when; };
  struct Victory { Stamp when; };
  struct Equip {
    entt::entity entity;
    fl::loot::EquipmentSlot slot;
    EquipmentAppearance appearance;
  };
  struct InspectionUpdate {
    entt::entity entity;
    InspectionDetails details;
    EquipmentAppearance appearance;
  };
  using Notice = std::variant<Spawn, Remove, EncounterStarted, EncounterEnded, Victory, Equip, InspectionUpdate,
                              fl::presentation::StampedCombatVisualEvent>;
  std::vector<Notice> pending_;

  template<class Event>
  using PartySubscription = fl::events::PartyBus::Subscription<Event>;
  PartySubscription<fl::events::MemberJoined> joined_;
  PartySubscription<fl::events::RosterTransferCommitted> transferred_;
  PartySubscription<fl::events::PartyCombatStarted> started_;
  PartySubscription<fl::events::PartyLeftCombat> left_;
  PartySubscription<fl::events::PartyVictory> victory_;
  PartySubscription<fl::events::EquipmentEquipped> equipped_;
  fl::events::RaidBus::Subscription<fl::events::RaidStarted> raid_;
  fl::presentation::CombatVisualBus::Subscription<fl::presentation::StampedCombatVisualEvent> visual_;

  void spawn(const entt::registry& registry, entt::entity entity, bool hostile, Stamp when) {
    using namespace fl::ecs::components;
    if (!registry.valid(entity) || (hostile && registry.all_of<FledEncounter>(entity))) return;
    const auto* stats = registry.try_get<Stats>(entity);
    if (!stats) return;
    const auto* identity = registry.try_get<MonsterIdentity>(entity);
    pending_.emplace_back(Spawn{{entity, hostile, stats->is_alive(), registry.all_of<Freeze>(entity),
        identity ? std::optional{identity->kind} : std::nullopt,
        hostile ? EquipmentAppearance{} : equipment_appearance(registry, entity)}, when});
  }

  void start_encounter(const entt::registry& registry, std::span<const entt::entity> enemies,
                       std::string_view arena, Stamp when) {
    pending_.emplace_back(EncounterStarted{arena});
    for (auto entity : enemies) spawn(registry, entity, true, when);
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
    victory_.reset();
    equipped_.reset();
    raid_.reset();
    visual_.reset();
    pending_.clear();
  }

  void open(const fl::presentation::SessionContext& session, std::size_t index,
            std::function<bool(entt::entity)> is_inspected = {}) {
    close();
    using namespace fl::events;
    const auto& parties = session.account.account_data().parties();
    if (index >= parties.size()) return;
    const auto& party = parties[index];
    const auto& registry = session.account.reg();
    const auto& now = session.presentation_now;
    const auto party_id = party.party_id();
    const auto events = session.party_events(index).outcomes;
    joined_ = events.subscribe<MemberJoined>([this, &registry, now](const auto& event) {
      spawn(registry, event.member, false, now());
    });
    transferred_ = events.subscribe<RosterTransferCommitted>(
        [this, &registry, now, party_id](const auto& event) {
          if (event.source_party == party_id) pending_.emplace_back(Remove{event.member});
          if (event.destination_party == party_id)
            spawn(registry, event.member, false, now());
        });
    started_ = events.subscribe<PartyCombatStarted>([this, &registry, now](const auto& event) {
      start_encounter(registry, event.enemies, event.arena, now());
    });
    left_ = events.subscribe<PartyLeftCombat>([this, now](const auto&) {
      pending_.emplace_back(EncounterEnded{now()});
    });
    victory_ = events.subscribe<PartyVictory>([this, now](const auto&) {
      pending_.emplace_back(Victory{now()});
    });
    equipped_ = events.subscribe<EquipmentEquipped>([this, &registry](const auto& event) {
      pending_.emplace_back(Equip{event.member, event.slot, equipment_appearance(registry, event.member)});
    });
    raid_ = session.raid_outcomes.subscribe<RaidStarted>([this, &registry, now](const auto& event) {
      start_encounter(registry, event.enemies, event.arena, now());
    });
    visual_ = session.combat_visuals.subscribe<fl::presentation::StampedCombatVisualEvent>(
        [this, account = session.account, is_inspected = std::move(is_inspected)](const auto& stamp) {
          using namespace fl::presentation;
          const auto entity = visual_actor(stamp.event);
          const auto refresh = std::visit([](const auto& event) {
            using Event = std::decay_t<decltype(event)>;
            return std::is_same_v<Event, CombatantDetailsChanged> ||
                   std::is_same_v<Event, CombatantRetiring> ||
                   std::is_same_v<Event, CombatantDamaged> ||
                   std::is_same_v<Event, CombatantDied> ||
                   std::is_same_v<Event, CombatantRevived> ||
                   std::is_same_v<Event, CombatantLevelledUp> ||
                   std::is_same_v<Event, fl::events::FreezeStarted> ||
                   std::is_same_v<Event, fl::events::FreezeEnded>;
          }, stamp.event);
          if (refresh && is_inspected && is_inspected(entity)) {
            if (auto details = read_inspection_details(account, entity))
              pending_.emplace_back(InspectionUpdate{entity, std::move(*details),
                                                       equipment_appearance(account.reg(), entity)});
          }
          if (!std::holds_alternative<CombatantDetailsChanged>(stamp.event)) pending_.emplace_back(stamp);
        });

    // Session or screen selection is an explicit scene entry. Load the current
    // participants once, including a raid already active before scene entry.
    const auto entered = now();
    for (const auto& member : party.members())
      spawn(registry, member.member_id(), false, entered);
    if (party.has_encounter()) {
      const auto& encounter = party.encounter_data();
      start_encounter(registry, encounter.attackers().members(), encounter.arena_id(), entered);
    }
  }

  template<class Models> void apply(Models& models) {
    for (auto& notice : pending_) {
      std::visit([&](auto& event) {
        using Event = std::decay_t<decltype(event)>;
        if constexpr (std::is_same_v<Event, Spawn>) models.assign(event.model, event.when);
        else if constexpr (std::is_same_v<Event, Remove>) models.remove(event.entity);
        else if constexpr (std::is_same_v<Event, EncounterStarted>) models.begin_encounter(event.arena);
        else if constexpr (std::is_same_v<Event, EncounterEnded>) models.end_encounter(event.when);
        else if constexpr (std::is_same_v<Event, Victory>) models.celebrate(event.when);
        else if constexpr (std::is_same_v<Event, Equip>) models.update_equipment(event.entity, event.slot, event.appearance);
        else if constexpr (std::is_same_v<Event, InspectionUpdate>)
          models.refresh_inspection(event.entity, std::move(event.details), event.appearance);
        else models.receive(event);
      }, notice);
    }
    pending_.clear();
  }
};
}
