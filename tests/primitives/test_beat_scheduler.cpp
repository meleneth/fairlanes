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
