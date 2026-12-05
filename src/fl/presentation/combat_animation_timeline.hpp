#pragma once
#include <boost/sml.hpp>
#include <algorithm>
#include "fl/skills/skill_visuals.hpp"
#include "fl/presentation/combat_visual_events.hpp"
#include <map>
#include <memory>
#include <type_traits>

namespace fl::presentation {
namespace pose {
struct Idle {};
struct Windup {};
struct Strike {};
struct Recovery {};
struct Dead {};
struct Cast {};
struct Release {};
struct Cancel {};
struct Elapsed {};
struct Die {};
struct Revive {};
struct Timing {
  std::uint64_t event_beat{};
  std::uint64_t entered{};
};
struct StampEntry {
  void operator()(Timing& timing) const { timing.entered = timing.event_beat; }
};
struct Table {
  auto operator()() const {
    using namespace boost::sml;
    return make_transition_table(
      *state<Idle> + event<Cast> = state<Windup>,
      state<Windup> + event<Release> = state<Strike>,
      state<Windup> + event<Cancel> = state<Idle>,
      state<Strike> + event<Elapsed> = state<Recovery>,
      state<Recovery> + event<Elapsed> = state<Idle>,
      state<Strike> + event<Cast> = state<Windup>,
      state<Recovery> + event<Cast> = state<Windup>,
      state<Idle> + event<Die> = state<Dead>,
      state<Windup> + event<Die> = state<Dead>,
      state<Strike> + event<Die> = state<Dead>,
      state<Recovery> + event<Die> = state<Dead>,
      state<Dead> + event<Revive> = state<Idle>,
      state<Idle> + on_entry<_> / StampEntry{},
      state<Windup> + on_entry<_> / StampEntry{},
      state<Strike> + on_entry<_> / StampEntry{},
      state<Recovery> + on_entry<_> / StampEntry{},
      state<Dead> + on_entry<_> / StampEntry{}
    );
  }
};
}
struct CombatPose { float lift{}, forward{}, swing{}, collapse{}; bool operator==(const CombatPose&) const = default; };

class CombatAnimationTimeline {
  using Beat=std::uint64_t;
  struct Actor {
    pose::Timing timing;
    boost::sml::sm<pose::Table> machine{timing};
    fl::skills::SkillVisualArchetype archetype{fl::skills::SkillVisualArchetype::Impact};
    template<class S> bool is() const { return machine.is(boost::sml::state<S>); }
    template<class E> void send(E event,Beat beat) {
      timing.event_beat = beat;
      machine.process_event(event);
    }
    void advance(Beat now) {
      if(is<pose::Strike>() && now>=timing.entered+2) send(pose::Elapsed{},timing.entered+2);
      if(is<pose::Recovery>() && now>=timing.entered+4) send(pose::Elapsed{},timing.entered+4);
    }
  };
  std::map<entt::entity,std::unique_ptr<Actor>> actors_;
  Beat now_{};
public:
  CombatAnimationTimeline() = default;
  CombatAnimationTimeline(const CombatAnimationTimeline&) = delete;
  CombatAnimationTimeline& operator=(const CombatAnimationTimeline&) = delete;
  CombatAnimationTimeline(CombatAnimationTimeline&&) = default;
  CombatAnimationTimeline& operator=(CombatAnimationTimeline&&) = default;

  void advance_to(Beat beat) {
    now_=std::max(now_,beat);
    for(auto& entry:actors_) entry.second->advance(now_);
  }
  void add(entt::entity id, bool alive, Beat beat) {
    auto actor = std::make_unique<Actor>();
    if (!alive) actor->send(pose::Die{}, beat >= 6 ? beat - 6 : 0);
    actors_.insert_or_assign(id, std::move(actor));
    advance_to(beat);
  }
  void remove(entt::entity id) { actors_.erase(id); }
  void reset() { actors_.clear(); now_ = 0; }

  void consume(const fl::presentation::StampedCombatVisualEvent& stamp) {
    const auto found = actors_.find(visual_actor(stamp.event));
    if (found == actors_.end()) return;
    advance_to(stamp.when.beat);
    auto& a = *found->second;
    std::visit([&](const auto& event) {
      using E=std::decay_t<decltype(event)>;
      if constexpr(std::is_same_v<E,fl::events::SkillCastStarted>) {
        a.archetype=fl::skills::visual_archetype_for(event.skill);
        a.send(pose::Cast{},now_);
      } else if constexpr(std::is_same_v<E,SkillExecutionReached>) {
        a.send(pose::Release{},now_);
      } else if constexpr(std::is_same_v<E,fl::events::SkillHitLanded>) {
        a.send(pose::Release{},now_);
      } else if constexpr(std::is_same_v<E,fl::events::SkillCastFinished>) {
        a.send(pose::Cancel{},now_);
      } else if constexpr(std::is_same_v<E,CombatantDied>) {
        a.send(pose::Die{},now_);
      } else if constexpr(std::is_same_v<E,CombatantRevived>) {
        a.send(pose::Revive{},now_);
      }
    },stamp.event);
  }
  CombatPose sample(entt::entity id) const {
    const auto it=actors_.find(id);
    if(it==actors_.end()) return {};
    const auto& a=*it->second;
    const float age=static_cast<float>(now_-a.timing.entered);
    using A=fl::skills::SkillVisualArchetype;
    const auto performance=[&](float p,bool windup) -> CombatPose {
      switch(a.archetype) {
      case A::Impact: case A::Slash: case A::Sweep:
        return windup ? CombatPose{0.1F*p,-0.2F*p,-0.85F*p,0}
                      : CombatPose{0.12F*p,0.65F*p,1.15F*p,0};
      case A::Bite:
        return windup ? CombatPose{0,-0.3F*p,0,0}
                      : CombatPose{0.08F*p,0.85F*p,0,0};
      case A::Projectile:
        return {0,-0.08F*p,(windup?-0.55F:0.35F)*p,0};
      case A::Aura: case A::Observe:
        return {0.025F*p,0,0.12F*p,0};
      case A::Burst: case A::Beam: case A::Heal: case A::Cleanse:
      case A::Glitch: case A::Field:
        return {0.18F*p,0,(windup?0.65F:0.95F)*p,0};
      }
      return {};
    };
    if(a.is<pose::Windup>()) {
      const float p=std::min(1.0F,age/3);
      return performance(p,true);
    }
    if(a.is<pose::Strike>()) {
      const float p=std::min(1.0F,(age+1)/2);
      return performance(p,false);
    }
    if(a.is<pose::Recovery>()) {
      const float p=1-std::min(1.0F,age/4);
      return performance(p,false);
    }
    if(a.is<pose::Dead>()) return {0,0,0,std::min(1.0F,age/6)};
    return {};
  }
};
static_assert(!std::is_copy_constructible_v<CombatAnimationTimeline>);
static_assert(!std::is_copy_assignable_v<CombatAnimationTimeline>);
static_assert(std::is_move_constructible_v<CombatAnimationTimeline>);
static_assert(std::is_move_assignable_v<CombatAnimationTimeline>);
} // namespace fl::presentation
