#pragma once

#include "fl/presentation/session_context.hpp"

namespace fl::mobile {
int run_platform(fl::presentation::SessionContext initial,
                 fl::presentation::SessionSelectionIntents intents,
                 fl::presentation::SessionSelectionOutcomes outcomes);
}

int fairlanes_mobile_entry();
