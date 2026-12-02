#pragma once
#include <boost/sml.hpp>
#include <algorithm>
#include <cmath>
#include "battlefield_visuals.hpp"

namespace fl::mobile {
namespace pose {
struct Idle {};
struct Windup {};
struct Strike {};
struct Recovery {};
struct Dead {};
struct Cast {};
struct Release {};
struct Elapsed {};
struct Die {};
struct Revive {};
struct Table {
  auto operator()() const {
    using namespace boost::sml;
    return make_transition_table(
      *state<Idle> + event<Cast> = state<Windup>,
      state<Windup> + event<Release> = state<Strike>,
      state<Strike> + event<Elapsed> = state<Recovery>,
      state<Recovery> + event<Elapsed> = state<Idle>,
      state<Strike> + event<Cast> = state<Windup>,
      state<Recovery> + event<Cast> = state<Windup>,
      state<Idle> + event<Die> = state<Dead>,
      state<Windup> + event<Die> = state<Dead>,
      state<Strike> + event<Die> = state<Dead>,
      state<Recovery> + event<Die> = state<Dead>,
      state<Dead> + event<Revive> = state<Idle>
    );
  }
};
}
struct CombatPose { float lift{}, forward{}, swing{}, collapse{}; };
class CombatAnimation {
  boost::sml::sm<pose::Table> machine_;
  float elapsed_{};
  using Archetype=fl::skills::SkillVisualArchetype;
  Archetype attack_{Archetype::Impact};
  static constexpr float strike_seconds=0.16F, recovery_seconds=0.28F;
  template<class Event> void send(Event event) {
    if(machine_.process_event(event)) elapsed_=0;
  }
  template<class State> bool is() const { return machine_.is(boost::sml::state<State>); }
public:
  void advance(const BattlefieldVisual& visual,bool alive,float seconds) {
    elapsed_+=std::clamp(seconds,0.0F,0.25F);
    if(!alive) { send(pose::Die{}); return; }
    if(is<pose::Dead>()) send(pose::Revive{});
    if(visual.casting) { attack_=*visual.casting; send(pose::Cast{}); }
    else if(is<pose::Windup>()) send(pose::Release{});
    if(is<pose::Strike>() && elapsed_>=strike_seconds) send(pose::Elapsed{});
    if(is<pose::Recovery>() && elapsed_>=recovery_seconds) send(pose::Elapsed{});
  }
  CombatPose sample() const {
    const bool melee=attack_==Archetype::Impact || attack_==Archetype::Slash ||
      attack_==Archetype::Bite || attack_==Archetype::Sweep;
    if(is<pose::Windup>()) {
      const float p=std::min(1.0F,elapsed_/0.20F);
      return {0.10F*p,-0.20F*p,-0.85F*p,0};
    }
    if(is<pose::Strike>()) {
      const float p=std::min(1.0F,elapsed_/strike_seconds);
      const float ease=std::sin(p*1.5707963F);
      return {0.12F,melee?(-0.20F+0.85F*ease):0.10F*ease,-0.85F+2.0F*ease,0};
    }
    if(is<pose::Recovery>()) {
      const float fade=1.0F-std::min(1.0F,elapsed_/recovery_seconds);
      return {0.12F*fade,(melee?0.65F:0.10F)*fade,1.15F*fade,0};
    }
    if(is<pose::Dead>()) return {0,0,0,std::min(1.0F,elapsed_/0.45F)};
    return {};
  }
};
} // namespace fl::mobile
