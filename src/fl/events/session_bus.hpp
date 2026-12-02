#pragma once

#include <variant>
#include "sr/variant_bus.hpp"

namespace fl::events {
struct WallTimeElapsed { double seconds{}; };
struct SimulationSuspended {};
struct SimulationResumed {};
struct SimulationRateRequested { int multiplier{1}; };
struct SimulationClockReset {};
struct RenderPreparationRequested {};
using SessionEvent = std::variant<WallTimeElapsed, SimulationSuspended, SimulationResumed,
    SimulationRateRequested, SimulationClockReset, RenderPreparationRequested>;
using SessionBus = seerin::VariantBus<SessionEvent>;
}
