#pragma once

#include <algorithm>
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
    const auto frequency = clock_.effective_beats_per_wall_second();
    pending_beats_ += static_cast<long double>(seconds) * frequency;
    // Wall-time inputs are doubles, so equivalent partitions may differ by
    // rounding at a beat boundary. Retain the fractional carry between inputs.
    constexpr long double boundary_tolerance = 1e-12L;
    for (int i = 0; i < kMaxBeatsPerInput && pending_beats_ >= 1 - boundary_tolerance; ++i) {
      pending_beats_ -= 1;
      animation_offset_ += 1.0L / frequency - 1.0L / WorldClock::kBeatsPerSecond;
      const BeatDispatch dispatch{dispatching_};
      beat_();
    }
  }
  fl::events::SimulationRateApplied set_rate(int multiplier) {
    reset();
    clock_.set_beat_rate_multiplier(multiplier);
    return {clock_.beat_rate_multiplier(), clock_.effective_beats_per_wall_second()};
  }
  void view_paused(bool paused) noexcept { view_paused_ = paused; }
  void toggle_autoplay() noexcept { autoplay_ = !autoplay_; reset(); }
  [[nodiscard]] bool autoplay() const noexcept { return autoplay_; }
  // The established scheduler reset discards pending work. Preserve only the
  // portion that could already have been displayed before the reset.
  void reset() noexcept {
    presentation_offset_ += visible_fraction();
    animation_offset_ += visible_fraction() / clock_.effective_beats_per_wall_second();
    pending_beats_ = 0;
  }
  [[nodiscard]] double presentation_seconds() const noexcept {
    return static_cast<double>((static_cast<long double>(clock_.elapsed_beats()) +
                                presentation_offset_ + visible_fraction()) /
                               WorldClock::kBeatsPerSecond);
  }
  // SDL clips run in elapsed, unscaled seconds. A scheduled beat contributes
  // its wall interval; explicit replay beats use the canonical interval.
  // Like presentation_seconds(), this stops at the next undispatched event.
  [[nodiscard]] double animation_seconds() const noexcept {
    return static_cast<double>(clock_.elapsed_beats() / static_cast<long double>(WorldClock::kBeatsPerSecond) +
                               animation_offset_ + visible_fraction() / clock_.effective_beats_per_wall_second());
  }
  void suspend() noexcept { suspended_ = true; reset(); }
  void resume() noexcept { suspended_ = false; reset(); }
private:
  struct BeatDispatch {
    bool& dispatching;
    const bool previous;
    explicit BeatDispatch(bool& active) : dispatching{active}, previous{std::exchange(active, true)} {}
    ~BeatDispatch() { dispatching = previous; }
  };

  [[nodiscard]] long double visible_fraction() const noexcept {
    // A frame may reach the next boundary during capped catch-up, but must
    // never evaluate past events that the scheduler has yet to dispatch.
    return dispatching_ ? 0.0L : std::clamp(pending_beats_, 0.0L, 1.0L);
  }

  static constexpr int kMaxBeatsPerInput = 32;
  WorldClock& clock_;
  std::function<void()> beat_;
  long double pending_beats_{};
  long double presentation_offset_{};
  long double animation_offset_{};
  bool dispatching_{};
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
