#pragma once
#include "fl/presentation/session_context.hpp"
#include <utility>
#include <vector>
#include <algorithm>

namespace fl::mobile {
// Notifications invalidate composition; defer reading until the simulation
// event dispatch finishes (PartyLeftCombat precedes encounter teardown).
class BattlefieldLifecycle {
  bool dirty_{};
  std::vector<entt::entity> equipment_;
  template<class Event>
  using Subscription = fl::events::PartyBus::Subscription<Event>;
  Subscription<fl::events::MemberJoined> joined_;
  Subscription<fl::events::RosterTransferCommitted> transferred_;
  Subscription<fl::events::HeroRecruited> recruited_;
  Subscription<fl::events::PartyCombatStarted> started_;
  Subscription<fl::events::PartyLeftCombat> left_;
  Subscription<fl::events::EquipmentEquipped> equipped_;
  Subscription<fl::events::PartyReturnedToTown> town_;
public:
  void bind(const fl::presentation::PartyOutcomes& events) {
    using namespace fl::events;
    const auto invalidate=[this](const auto&) { dirty_=true; };
    joined_=events.subscribe<MemberJoined>(invalidate);
    transferred_=events.subscribe<RosterTransferCommitted>(invalidate);
    recruited_=events.subscribe<HeroRecruited>(invalidate);
    started_=events.subscribe<PartyCombatStarted>(invalidate);
    left_=events.subscribe<PartyLeftCombat>(invalidate);
    equipped_=events.subscribe<EquipmentEquipped>([this](const auto& event) {
      if(std::find(equipment_.begin(),equipment_.end(),event.member)==equipment_.end())
        equipment_.push_back(event.member);
    });
    town_=events.subscribe<PartyReturnedToTown>(invalidate);
    dirty_=false;
    equipment_.clear();
  }
  struct Changes { bool structure; std::vector<entt::entity> equipment; };
  [[nodiscard]] Changes consume() {
    return {std::exchange(dirty_,false),std::exchange(equipment_,std::vector<entt::entity>{})};
  }
};
} // namespace fl::mobile
