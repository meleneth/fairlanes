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
  explicit BeatScheduler(WorldClock& clock, std::function<void()> beat)
      : clock_(clock), beat_(std::move(beat)) {}
  void elapsed(double seconds) {
    if (suspended_ || view_paused_ || !autoplay_ || !std::isfinite(seconds) || seconds < 0.0) return;
    pending_beats_ += static_cast<long double>(seconds) * clock_.effective_beats_per_wall_second();
    // Wall-time inputs are doubles, so equivalent partitions may differ by
    // rounding at a beat boundary. Retain the fractional carry between inputs.
    constexpr long double boundary_tolerance = 1e-12L;
    for (int i = 0; i < kMaxBeatsPerInput && pending_beats_ >= 1 - boundary_tolerance; ++i) {
      pending_beats_ -= 1;
      beat_();
    }
  }
  fl::events::SimulationRateApplied set_rate(int multiplier) {
    clock_.set_beat_rate_multiplier(multiplier);
    reset();
    return {clock_.beat_rate_multiplier(), clock_.effective_beats_per_wall_second()};
  }
  void view_paused(bool paused) noexcept { view_paused_ = paused; }
  void toggle_autoplay() noexcept { autoplay_ = !autoplay_; reset(); }
  [[nodiscard]] bool autoplay() const noexcept { return autoplay_; }
  void reset() noexcept { pending_beats_ = 0; }
  void suspend() noexcept { suspended_ = true; reset(); }
  void resume() noexcept { suspended_ = false; reset(); }
private:
  static constexpr int kMaxBeatsPerInput = 32;
  WorldClock& clock_;
  std::function<void()> beat_;
  long double pending_beats_{};
  bool suspended_{};
  bool view_paused_{};
  bool autoplay_{true};
};

// Wiring only. Each listener delegates to its specific behavior owner.
class BeatSchedulerWiring {
public:
  BeatSchedulerWiring(fl::events::SessionBus& bus, BeatScheduler& scheduler)
      : elapsed_(bus.subscribe<fl::events::WallTimeElapsed>(
          [&scheduler](const auto& event) { scheduler.elapsed(event.seconds); })),
        suspend_(bus.subscribe<fl::events::SimulationSuspended>(
          [&scheduler](const auto&) { scheduler.suspend(); })),
        resume_(bus.subscribe<fl::events::SimulationResumed>(
          [&scheduler](const auto&) { scheduler.resume(); })),
        rate_(bus.subscribe<fl::events::SimulationRateRequested>(
          [&bus, &scheduler](const auto& event) {
            bus.emit(scheduler.set_rate(event.multiplier));
          })),
        reset_(bus.subscribe<fl::events::SimulationClockReset>(
          [&scheduler](const auto&) { scheduler.reset(); })),
        view_(bus.subscribe<fl::events::SimulationViewPaused>(
          [&scheduler](const auto& event) { scheduler.view_paused(event.paused); })) {}
private:
  fl::events::SessionBus::Subscription<fl::events::WallTimeElapsed> elapsed_;
  fl::events::SessionBus::Subscription<fl::events::SimulationSuspended> suspend_;
  fl::events::SessionBus::Subscription<fl::events::SimulationResumed> resume_;
  fl::events::SessionBus::Subscription<fl::events::SimulationRateRequested> rate_;
  fl::events::SessionBus::Subscription<fl::events::SimulationClockReset> reset_;
  fl::events::SessionBus::Subscription<fl::events::SimulationViewPaused> view_;
};
}
