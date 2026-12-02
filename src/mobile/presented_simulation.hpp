#pragma once
#include "fl/grand_central.hpp"
#include "combat_animation_timeline.hpp"

namespace fl::mobile {
class PresentedSimulation {
  fl::GrandCentral game_;
  CombatAnimationTimeline timeline_;
public:
  template<class... Args> explicit PresentedSimulation(Args&&... args)
      : game_(std::forward<Args>(args)...) {
    game_.reg().ctx().emplace<fl::presentation::CombatVisualEvents>();
  }
  fl::GrandCentral& game() noexcept { return game_; }
  const CombatAnimationTimeline& timeline() const noexcept { return timeline_; }
  void advance_beat() {
    game_.advance_beat([this] {
      timeline_.drain(game_.reg(),game_.world_clock().elapsed_beats());
      return true;
    });
  }
};
} // namespace fl::mobile
