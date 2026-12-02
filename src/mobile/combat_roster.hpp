#pragma once
#include <vector>
#include "fl/primitives/encounter_data.hpp"

namespace fl::mobile {
// In Fairlanes monsters attack the party, which defends. The ownership
// predicate additionally prevents friendly entities from appearing as enemies.
inline std::vector<entt::entity> hostile_combatants(const entt::registry& registry,
                                                    const fl::primitives::EncounterData& encounter) {
  std::vector<entt::entity> result;
  for (const auto entity : encounter.attackers().members()) {
    if (encounter.is_bad_guy(entity) && registry.valid(entity))
      result.push_back(entity);
  }
  return result;
}
} // namespace fl::mobile
