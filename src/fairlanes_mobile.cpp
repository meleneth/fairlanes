#include "fl/grand_central.hpp"
#include "fl/primitives/objective_system.hpp"
#include "mobile/platform.hpp"
#include <memory>

int fairlanes_mobile_entry() {
  using namespace fl::presentation;
  fl::GrandCentral journey{1, 1, 0, true, true, std::nullopt, true, true};
  journey.innervate_event_system();
  std::unique_ptr<fl::GrandCentral> chaos;
  SessionSelectionBus bus;
  const auto context_for = [](fl::GrandCentral& world) -> SessionContext {
    auto account = world.account_context(0);
    auto& account_data = account.account_data();
    auto* story = world.objectives();
    const auto presentation_now = [&world] {
      return PresentationStamp{world.world_clock().elapsed_beats(), world.presentation_seconds()};
    };
    auto* visuals = account.reg().ctx().find<CombatVisualEvents>();
    if (!visuals) visuals = &account.reg().ctx().emplace<CombatVisualEvents>(presentation_now);
    return {{account.reg(), account.account_data()}, SessionIntents{world.session_bus()},
            world.world_clock(), story,
            story ? StoryIntents{story->bus()} : StoryIntents{},
            story ? StoryOutcomes{story->bus()} : StoryOutcomes{},
            [&account_data](std::size_t index) -> PartyInteraction {
              if (index >= account_data.parties().size()) return {};
              auto& events = account_data.party(index).party_bus();
              return {PartyIntents{events}, PartyOutcomes{events}};
            },
            [&world] { return world.simulation_autoplay(); },
            visuals->observe(), RaidOutcomes{account_data.raid_bus()}, presentation_now};
  };
  auto enter = bus.subscribe<ChaosRequested>([&](const auto&) {
    if (chaos) return;
    chaos = std::make_unique<fl::GrandCentral>(1, 5, 5, true, false, 0xFA17ULL, false, false);
    chaos->innervate_event_system(false);
    bus.emit(SessionSelectionEvent{SessionChanged{context_for(*chaos), true}});
  });
  auto leave = bus.subscribe<JourneyRequested>([&](const auto&) {
    if (!chaos) return;
    journey.session_bus().emit(fl::events::SessionEvent{fl::events::SimulationClockReset{}});
    bus.emit(SessionSelectionEvent{SessionChanged{context_for(journey), false}});
    chaos.reset();
  });
  return fl::mobile::run_platform(context_for(journey), SessionSelectionIntents{bus},
                                  SessionSelectionOutcomes{bus});
}
