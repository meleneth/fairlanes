#include "fl/grand_central.hpp"
#include "fl/presentation/session_context.hpp"
#include <memory>

namespace fl::mobile {
int run_platform(fl::presentation::SessionContext initial,
                 fl::presentation::SessionSelectionBus& selection_bus);
}

int fairlanes_mobile_entry() {
  using namespace fl::presentation;
  fl::GrandCentral journey{1, 1, 0, true, true, std::nullopt, true, true};
  journey.innervate_event_system();
  std::unique_ptr<fl::GrandCentral> chaos;
  SessionSelectionBus bus;
  const auto context_for = [](fl::GrandCentral& world) -> SessionContext {
    return {world.account_context(0), world.session_bus(), world.world_clock(),
            world.objectives(), [&world] { return world.simulation_autoplay(); }};
  };
  auto enter = bus.subscribe<ChaosRequested>([&](const auto&) {
    if (chaos) return;
    chaos = std::make_unique<fl::GrandCentral>(1, 5, 5, false, false, 0xFA17ULL, false, false);
    chaos->innervate_event_system(false);
    bus.emit(SessionSelectionEvent{SessionChanged{context_for(*chaos), true}});
  });
  auto leave = bus.subscribe<JourneyRequested>([&](const auto&) {
    if (!chaos) return;
    journey.session_bus().emit(fl::events::SessionEvent{fl::events::SimulationClockReset{}});
    bus.emit(SessionSelectionEvent{SessionChanged{context_for(journey), false}});
    chaos.reset();
  });
  return fl::mobile::run_platform(context_for(journey), bus);
}
