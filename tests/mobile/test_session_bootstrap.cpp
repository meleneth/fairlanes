#include <optional>

#include <catch2/catch_test_macros.hpp>

#include "fl/primitives/account_data.hpp"
#include "mobile/platform.hpp"

int fl::mobile::run_platform(fl::presentation::SessionContext initial,
                             fl::presentation::SessionSelectionIntents intents,
                             fl::presentation::SessionSelectionOutcomes outcomes) {
  using namespace fl::events;
  using namespace fl::presentation;

  std::optional<SessionContext> active{initial};
  int switches = 0;
  auto changed = outcomes.subscribe<SessionChanged>([&](const auto& event) {
    ++switches;
    active.emplace(event.context);
    if (event.chaos) {
      CHECK(active->story == nullptr);
      REQUIRE(active->account.account_data().parties().size() == 5);
      CHECK(active->account.account_data().party(0).members().size() == 5);
    } else {
      CHECK(active->story == initial.story);
    }
  });
  const double interval = 1.0 / initial.clock.effective_beats_per_wall_second();
  active->events.publish(WallTimeElapsed{interval / 2});
  CHECK(initial.clock.elapsed_beats() == 0);
  intents.publish(ChaosRequested{});
  CHECK(switches == 1);
  intents.publish(ChaosRequested{});
  CHECK(switches == 1);
  active->events.publish(WallTimeElapsed{interval});
  CHECK(active->clock.elapsed_beats() == 1);
  CHECK(initial.clock.elapsed_beats() == 0);
  intents.publish(JourneyRequested{});
  CHECK(switches == 2);
  active->events.publish(WallTimeElapsed{interval / 2});
  CHECK(active->clock.elapsed_beats() == 0);
  active->events.publish(WallTimeElapsed{interval / 2});
  CHECK(active->clock.elapsed_beats() == 1);
  return 0;
}

TEST_CASE("Mobile bootstrap switches between ordinary worlds through session intents",
          "[mobile][events][architecture]") {
  CHECK(fairlanes_mobile_entry() == 0);
}
