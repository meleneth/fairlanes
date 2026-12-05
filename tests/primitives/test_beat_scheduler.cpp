#include <catch2/catch_approx.hpp>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include "fl/primitives/beat_scheduler.hpp"

TEST_CASE("Wall-time events drive deterministic bounded beats through scoped wiring",
          "[clock][events][architecture]") {
  fl::primitives::WorldClock clock;
  fl::events::SessionBus bus;
  fl::primitives::BeatScheduler scheduler{clock, [&] { clock.advance_beat(); }};
  fl::primitives::BeatSchedulerWiring wiring{bus, scheduler};
  const auto elapsed = [&](double seconds) {
    bus.emit(fl::events::SessionEvent{fl::events::WallTimeElapsed{seconds}});
  };
  const double interval = 1.0 / clock.effective_beats_per_wall_second();
  elapsed(interval / 2);
  CHECK(clock.elapsed_beats() == 0);
  elapsed(interval / 2);
  CHECK(clock.elapsed_beats() == 1);
  elapsed(interval / 2);
  int applied = 0;
  auto rate = bus.subscribe<fl::events::SimulationRateApplied>([&](const auto& event) {
    applied = event.multiplier;
    CHECK(event.beats_per_second == 2 * clock.kBeatsPerSecond);
  });
  bus.emit(fl::events::SessionEvent{fl::events::SimulationRateRequested{2}});
  CHECK(applied == 2);
  elapsed(interval / 4);
  CHECK(clock.elapsed_beats() == 1);
  elapsed(interval / 4);
  CHECK(clock.elapsed_beats() == 2);
  bus.emit(fl::events::SessionEvent{fl::events::SimulationSuspended{}});
  elapsed(100);
  CHECK(clock.elapsed_beats() == 2);
  bus.emit(fl::events::SessionEvent{fl::events::SimulationResumed{}});
  elapsed(100);
  CHECK(clock.elapsed_beats() == 34);
  elapsed(0);
  CHECK(clock.elapsed_beats() == 66);
}

TEST_CASE("Scheduler listener lifetime is scoped", "[clock][events][architecture]") {
  fl::primitives::WorldClock clock;
  fl::events::SessionBus bus;
  fl::primitives::BeatScheduler scheduler{clock, [&] { clock.advance_beat(); }};
  {
    fl::primitives::BeatSchedulerWiring wiring{bus, scheduler};
    bus.emit(fl::events::SessionEvent{fl::events::WallTimeElapsed{1.0}});
    REQUIRE(clock.elapsed_beats() > 0);
  }
  const auto before = clock.elapsed_beats();
  bus.emit(fl::events::SessionEvent{fl::events::WallTimeElapsed{1.0}});
  CHECK(clock.elapsed_beats() == before);
}

TEST_CASE("View suspension and autoplay do not reinterpret accumulated time", "[clock][events][architecture]") {
  fl::primitives::WorldClock clock;
  fl::events::SessionBus bus;
  fl::primitives::BeatScheduler scheduler{clock, [&] { clock.advance_beat(); }};
  fl::primitives::BeatSchedulerWiring wiring{bus, scheduler};
  const double interval = 1.0 / clock.effective_beats_per_wall_second();
  const auto elapsed = [&](double seconds) {
    bus.emit(fl::events::SessionEvent{fl::events::WallTimeElapsed{seconds}});
  };
  elapsed(interval / 2);
  bus.emit(fl::events::SessionEvent{fl::events::SimulationViewPaused{true}});
  elapsed(100);
  CHECK(clock.elapsed_beats() == 0);
  bus.emit(fl::events::SessionEvent{fl::events::SimulationViewPaused{false}});
  elapsed(interval / 2);
  CHECK(clock.elapsed_beats() == 1);
  scheduler.toggle_autoplay();
  elapsed(100);
  CHECK(clock.elapsed_beats() == 1);
  scheduler.toggle_autoplay();
  elapsed(interval);
  CHECK(clock.elapsed_beats() == 2);
}

TEST_CASE("Presentation samples the scheduler fraction and dispatches at logical beat boundaries",
          "[clock][presentation]") {
  using Catch::Approx;
  fl::primitives::WorldClock clock;
  std::vector<double> occurrence_times;
  fl::primitives::BeatScheduler* active{};
  fl::primitives::BeatScheduler scheduler{clock, [&] {
    clock.advance_beat();
    occurrence_times.push_back(active->presentation_seconds());
  }};
  active = &scheduler;
  const auto interval = 1.0 / clock.kBeatsPerSecond;

  for (int frame = 1; frame <= 4; ++frame) {
    scheduler.elapsed(interval / 5);
    CHECK(clock.elapsed_beats() == 0);
    CHECK(scheduler.presentation_seconds() == Approx(frame * interval / 5));
  }
  scheduler.elapsed(2.5 * interval);
  REQUIRE(occurrence_times.size() == 3);
  for (std::size_t index = 0; index < occurrence_times.size(); ++index)
    CHECK(occurrence_times[index] == Approx(static_cast<double>(index + 1) * interval));
  CHECK(scheduler.presentation_seconds() == Approx(3.3 * interval));
}

TEST_CASE("Rate changes and suspension preserve the presentation anchor and simulation reset rules",
          "[clock][presentation]") {
  using Catch::Approx;
  fl::primitives::WorldClock clock;
  fl::primitives::BeatScheduler scheduler{clock, [&] { clock.advance_beat(); }};
  const auto interval = 1.0 / clock.kBeatsPerSecond;

  scheduler.elapsed(interval / 2);
  scheduler.set_rate(4);
  CHECK(scheduler.presentation_seconds() == Approx(interval / 2));
  scheduler.elapsed(interval / 8);
  CHECK(scheduler.presentation_seconds() == Approx(interval));
  CHECK(clock.elapsed_beats() == 0);

  scheduler.suspend();
  scheduler.elapsed(80);
  scheduler.resume();
  CHECK(scheduler.presentation_seconds() == Approx(interval));
  scheduler.elapsed(interval / 4);
  CHECK(clock.elapsed_beats() == 1);
  CHECK(scheduler.presentation_seconds() == Approx(2 * interval));

  scheduler.set_rate(1);
  scheduler.elapsed(interval / 4);
  CHECK(scheduler.presentation_seconds() == Approx(2.25 * interval));
  scheduler.view_paused(true);
  scheduler.elapsed(interval);
  CHECK(scheduler.presentation_seconds() == Approx(2.25 * interval));
  scheduler.view_paused(false);
  scheduler.elapsed(interval * 0.75);
  CHECK(clock.elapsed_beats() == 2);
  CHECK(scheduler.presentation_seconds() == Approx(3 * interval));
}

TEST_CASE("A presentation frame cannot run past a capped simulation backlog", "[clock][presentation]") {
  using Catch::Approx;
  fl::primitives::WorldClock clock;
  std::vector<double> occurrence_times;
  fl::primitives::BeatScheduler* active{};
  fl::primitives::BeatScheduler scheduler{clock, [&] {
    clock.advance_beat();
    occurrence_times.push_back(active->presentation_seconds());
  }};
  active = &scheduler;
  const auto interval = 1.0 / clock.kBeatsPerSecond;
  scheduler.elapsed(100);
  const auto before = scheduler.presentation_seconds();
  CHECK(before == Approx((clock.elapsed_beats() + 1) * interval));
  const auto next = occurrence_times.size();
  scheduler.elapsed(0);
  REQUIRE(occurrence_times.size() > next);
  CHECK(occurrence_times[next] == Approx(before));
  CHECK(scheduler.presentation_seconds() > before);
}

TEST_CASE("Skeletal time consumes unscaled intervals across speed and frame changes",
          "[clock][presentation][animation]") {
  using Catch::Approx;
  fl::primitives::WorldClock clock;
  fl::primitives::BeatScheduler* active{};
  std::vector<double> occurrences;
  fl::primitives::BeatScheduler scheduler{clock, [&] {
    clock.advance_beat();
    occurrences.push_back(active->animation_seconds());
  }};
  active = &scheduler;
  const auto interval = 1.0 / clock.kBeatsPerSecond;
  scheduler.elapsed(interval * 0.5);
  scheduler.set_rate(4);
  CHECK(scheduler.animation_seconds() == Approx(interval * 0.5));
  scheduler.elapsed(interval * 0.1);
  scheduler.elapsed(interval * 0.525);
  REQUIRE(occurrences.size() == 2);
  CHECK(occurrences[0] == Approx(interval * 0.75));
  CHECK(occurrences[1] == Approx(interval));
  CHECK(scheduler.animation_seconds() == Approx(interval * 1.125));
  scheduler.view_paused(true);
  scheduler.elapsed(interval * 10);
  CHECK(scheduler.animation_seconds() == Approx(interval * 1.125));
}
