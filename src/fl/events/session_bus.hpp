#pragma once

#include <variant>
#include "sr/variant_bus.hpp"

namespace fl::events {
struct WallTimeElapsed { double seconds{}; };
struct SimulationSuspended {};
struct SimulationResumed {};
struct SimulationRateRequested { int multiplier{1}; };
struct SimulationRateApplied { int multiplier; int beats_per_second; };
struct SimulationClockReset {};
struct RenderPreparationRequested {};
struct SimulationAutoplayToggleRequested {};
struct SimulationViewPaused { bool paused{}; };
using SessionEvent = std::variant<WallTimeElapsed, SimulationSuspended, SimulationResumed,
    SimulationRateRequested, SimulationRateApplied, SimulationClockReset, RenderPreparationRequested,
    SimulationAutoplayToggleRequested, SimulationViewPaused>;
using SessionBus = seerin::VariantBus<SessionEvent>;
}
