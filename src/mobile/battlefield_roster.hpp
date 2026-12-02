#pragma once
#include <array>
#include <cstddef>
#include <entt/entity/entity.hpp>
#include <entt/entity/registry.hpp>
#include "fl/context.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/ecs/components/stats.hpp"
#include "combat_roster.hpp"

namespace fl::mobile {
inline constexpr std::size_t battlefield_capacity=6;
struct BattlefieldOccupant {
  entt::entity entity{entt::null};
  bool alive{};
  bool operator==(const BattlefieldOccupant&) const = default;
};
struct BattlefieldRoster {
  std::array<BattlefieldOccupant,battlefield_capacity> heroes{}, enemies{};
  bool operator==(const BattlefieldRoster&) const = default;
};
inline BattlefieldRoster battlefield_roster(const fl::context::AccountCtx& account,std::size_t selected) {
  BattlefieldRoster result;
  const auto& parties=account.account_data().parties();
  if(selected>=parties.size()) return result;
  const auto& party=parties[selected];
  const auto occupant=[&](entt::entity entity) {
    if(!account.reg().valid(entity)) return BattlefieldOccupant{};
    const auto* stats=account.reg().try_get<fl::ecs::components::Stats>(entity);
    return BattlefieldOccupant{entity,stats && stats->hp_>0};
  };
  std::size_t index=0;
  for(const auto& member:party.members()) {
    if(index==result.heroes.size()) break;
    result.heroes[index++]=occupant(member.member_id());
  }
  if(party.has_encounter()) {
    index=0;
    for(const auto entity:hostile_combatants(party.encounter_data())) {
      if(index==result.enemies.size()) break;
      result.enemies[index++]=occupant(entity);
    }
  }
  return result;
}
} // namespace fl::mobile
