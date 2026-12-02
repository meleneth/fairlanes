#pragma once
#include "fl/context.hpp"
#include "fl/events/session_bus.hpp"
#include "fl/primitives/world_clock.hpp"
#include <functional>
#include <optional>

namespace fl::primitives { class ObjectiveSystem; }
namespace fl::presentation {
// Transitional presentation scope: no world ownership or simulation methods.
// Account access will be narrowed to immutable projections separately.
struct SessionContext {
  fl::context::AccountCtx account;
  fl::events::SessionBus& events;
  const fl::primitives::WorldClock& clock;
  fl::primitives::ObjectiveSystem* story;
  std::function<bool()> autoplay;
};
struct ChaosRequested {};
struct JourneyRequested {};
struct SessionChanged { SessionContext context; bool chaos; };
using SessionSelectionEvent = std::variant<ChaosRequested, JourneyRequested, SessionChanged>;
using SessionSelectionBus = seerin::VariantBus<SessionSelectionEvent>;
}
