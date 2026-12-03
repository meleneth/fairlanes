#pragma once

#include "fl/context.hpp"

namespace fl::ecs::systems {

class PartyGearing {
public:
  static fl::events::ScopedPartyListener bind_affinity_listener(fl::context::PartyCtx& ctx);
  static void commit(fl::context::PartyCtx& ctx);
};

} // namespace fl::ecs::systems
