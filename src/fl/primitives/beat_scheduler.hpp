#pragma once

#include <cmath>
#include <functional>
#include <utility>
#include "fl/events/session_bus.hpp"
#include "fl/primitives/world_clock.hpp"

namespace fl::primitives {
// Wall time is an input, never a source of simulation decisions inside a beat.
class BeatScheduler {
public:
  explicit BeatScheduler(const WorldClock& clock, std::function<void()> beat)
      : clock_(clock), beat_(std::move(beat)) {}
  void elapsed(double seconds) {
    if (suspended_ || !std::isfinite(seconds) || seconds < 0.0) return;
    pending_ += seconds;
    const double interval = 1.0 / clock_.effective_beats_per_wall_second();
    for (int i = 0; i < kMaxBeatsPerInput && pending_ >= interval; ++i) {
      beat_();
      pending_ -= interval;
    }
  }
  void reset() noexcept { pending_ = 0.0; }
  void suspend() noexcept { suspended_ = true; reset(); }
  void resume() noexcept { suspended_ = false; reset(); }
private:
  static constexpr int kMaxBeatsPerInput = 32;
  const WorldClock& clock_;
  std::function<void()> beat_;
  double pending_{};
  bool suspended_{};
};

// Wiring only. Each listener delegates to its specific behavior owner.
class BeatSchedulerWiring {
public:
  BeatSchedulerWiring(fl::events::SessionBus& bus, BeatScheduler& scheduler, WorldClock& clock)
      : elapsed_(bus.subscribe<fl::events::WallTimeElapsed>(
          [&scheduler](const auto& event) { scheduler.elapsed(event.seconds); })),
        suspend_(bus.subscribe<fl::events::SimulationSuspended>(
          [&scheduler](const auto&) { scheduler.suspend(); })),
        resume_(bus.subscribe<fl::events::SimulationResumed>(
          [&scheduler](const auto&) { scheduler.resume(); })),
        rate_(bus.subscribe<fl::events::SimulationRateRequested>(
          [&scheduler, &clock](const auto& event) {
            clock.set_beat_rate_multiplier(event.multiplier);
            scheduler.reset();
          })),
        reset_(bus.subscribe<fl::events::SimulationClockReset>(
          [&scheduler](const auto&) { scheduler.reset(); })) {}
private:
  fl::events::SessionBus::Subscription<fl::events::WallTimeElapsed> elapsed_;
  fl::events::SessionBus::Subscription<fl::events::SimulationSuspended> suspend_;
  fl::events::SessionBus::Subscription<fl::events::SimulationResumed> resume_;
  fl::events::SessionBus::Subscription<fl::events::SimulationRateRequested> rate_;
  fl::events::SessionBus::Subscription<fl::events::SimulationClockReset> reset_;
};
}
