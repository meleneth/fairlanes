#pragma once

#include <cstdint>
#include <type_traits>
#include <utility>
#include <variant>

#include <entt/entity/registry.hpp>

#include "fl/events/event_capability.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/presentation/presentation_clock.hpp"

namespace fl::presentation {
// Execution reached its authoritative resolution callback.
struct SkillExecutionReached {
  entt::entity source{entt::null};
  entt::entity target{entt::null};
  fl::skills::SkillKey skill{fl::skills::SkillId::Observe};
};
struct CombatantDied { entt::entity entity{entt::null}; };
// The source is still readable during this notification. It is destroyed as
// soon as dispatch returns.
struct CombatantRetiring { entt::entity entity{entt::null}; };
struct CombatantDetailsChanged { entt::entity entity{entt::null}; };
struct CombatantRevived { entt::entity entity{entt::null}; };
struct AttackMissed { entt::entity entity{entt::null}; };
struct CombatantLevelledUp { entt::entity entity{entt::null}; };
struct CombatantDamaged {
  entt::entity entity{entt::null};
  int lost_hp{};
};

using CombatVisualEvent = std::variant<fl::events::SkillCastStarted, fl::events::SkillCastFinished,
    fl::events::SkillHitLanded, SkillExecutionReached, CombatantDamaged,
    CombatantDied, CombatantRevived, CombatantRetiring, CombatantDetailsChanged, AttackMissed, CombatantLevelledUp, fl::events::CombatantFled,
    fl::events::FreezeStarted, fl::events::FreezeEnded>;
struct StampedCombatVisualEvent {
  PresentationStamp when;
  std::uint64_t sequence{};
  CombatVisualEvent event;
};

inline entt::entity visual_actor(const CombatVisualEvent& event) {
  return std::visit([](const auto& value) {
    using Event = std::decay_t<decltype(value)>;
    if constexpr (std::is_same_v<Event, fl::events::SkillCastStarted> ||
                  std::is_same_v<Event, fl::events::SkillCastFinished>) return value.caster;
    else if constexpr (std::is_same_v<Event, SkillExecutionReached> ||
                       std::is_same_v<Event, fl::events::SkillHitLanded> ||
                       std::is_same_v<Event, fl::events::CombatantFled>) return value.source;
    else if constexpr (std::is_same_v<Event, fl::events::FreezeStarted> ||
                       std::is_same_v<Event, fl::events::FreezeEnded>) return value.target;
    else return value.entity;
  }, event);
}

using CombatVisualBus = seerin::VariantBus<std::variant<StampedCombatVisualEvent>>;
using CombatVisualOutcomes = fl::events::EventObserver<CombatVisualBus, StampedCombatVisualEvent>;

// Optional, session-scoped producer. Listeners copy the facts for presentation
// after simulation dispatch has finished.
class CombatVisualEvents {
  PresentationClock clock_;
  std::uint64_t sequence_{};
  CombatVisualBus events_;
public:
  explicit CombatVisualEvents(PresentationClock clock) : clock_{std::move(clock)} {}
  [[nodiscard]] CombatVisualOutcomes observe() { return CombatVisualOutcomes{events_}; }
  template<class Event> void record(const Event& event) {
    events_.emit(StampedCombatVisualEvent{clock_(), sequence_++, event});
  }
};

template<class Event>
void record_combat_visual_event(entt::registry& reg, const Event& event) {
  if (auto* stream = reg.ctx().find<CombatVisualEvents>()) stream->record(event);
}

inline void record_combatant_details_changed(entt::registry& reg, entt::entity entity) {
  record_combat_visual_event(reg, CombatantDetailsChanged{entity});
}
}
