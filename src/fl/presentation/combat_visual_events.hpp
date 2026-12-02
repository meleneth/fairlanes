#pragma once
#include <entt/entity/registry.hpp>
#include <cstdint>
#include <utility>
#include <variant>
#include <vector>
#include "fl/events/party_bus.hpp"

namespace fl::presentation {
// Execution reached its authoritative resolution callback, not merely cast end.
struct SkillExecutionReached {
  entt::entity source{entt::null};
  entt::entity target{entt::null};
  fl::skills::SkillKey skill{fl::skills::SkillId::Observe};
};
struct CombatantDied {
  entt::entity entity{entt::null};
};
struct CombatantRevived {
  entt::entity entity{entt::null};
};
using CombatVisualEvent=std::variant<fl::events::SkillCastStarted,
    fl::events::SkillCastFinished,fl::events::SkillActionSelected,
    fl::events::SkillHitLanded,fl::events::PlayerDied,SkillExecutionReached,
    CombatantDied,CombatantRevived>;
struct StampedCombatVisualEvent {
  std::uint64_t beat{};
  std::uint64_t sequence{};
  CombatVisualEvent event;
};
// Optional registry-owned sink. Producers never depend on a renderer, and
// consumers drain after each simulation beat, not after each rendered frame.
class CombatVisualEvents {
  std::uint64_t beat_{}, sequence_{};
  std::vector<StampedCombatVisualEvent> pending_;
public:
  void begin_beat(std::uint64_t beat) noexcept { beat_=beat; }
  template<class Event> void record(const Event& event) {
    pending_.push_back({beat_,sequence_++,CombatVisualEvent{event}});
  }
  [[nodiscard]] std::vector<StampedCombatVisualEvent> drain() {
    return std::exchange(pending_,{});
  }
};
template<class Event>
void record_combat_visual_event(entt::registry& reg,const Event& event) {
  if(auto* journal=reg.ctx().find<CombatVisualEvents>()) journal->record(event);
}
} // namespace fl::presentation
