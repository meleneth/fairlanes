#pragma once

#include <optional>
#include <string>
#include <vector>

#include "fl/context.hpp"
#include "fl/ecs/components/combat_status.hpp"
#include "fl/ecs/components/dire_bleed.hpp"
#include "fl/ecs/components/freeze.hpp"
#include "fl/ecs/components/monster_identity.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/poison.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/timed_buffs.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/skills/skill_definition.hpp"

namespace fl::mobile {

// Own only values. Even a retired inspection remains readable without a registry.
struct InspectionDetails {
  fl::ecs::components::Stats stats;
  fl::ecs::systems::EffectiveCombatStats effective{};
  int level{1};
  bool player{};
  std::vector<std::string> skills;
  std::vector<std::string> effects;
};

inline std::optional<InspectionDetails> read_inspection_details(
    const fl::context::AccountReadCtx& account, entt::entity entity) {
  using namespace fl::ecs::components;
  const auto& reg = account.reg();
  if (!reg.valid(entity)) return std::nullopt;
  const auto* stats = reg.try_get<Stats>(entity);
  if (!stats) return std::nullopt;

  InspectionDetails result;
  result.stats = *stats;
  result.effective = fl::ecs::systems::effective_combat_stats(reg, entity);
  if (const auto* xp = reg.try_get<TrackXP>(entity)) result.level = xp->level_;
  if (const auto* member = reg.try_get<PartyMember>(entity)) {
    result.player = true;
    for (const auto skill : member->closet().skill_slots)
      if (skill) result.skills.push_back(fl::skills::display_name(*skill));
  } else if (const auto* monster = reg.try_get<MonsterIdentity>(entity)) {
    const auto* grimoire = account.account_data().discoveries().monster_grimoire(monster->kind);
    if (grimoire)
      for (const auto skill : grimoire->witnessed_skills())
        result.skills.push_back(fl::skills::display_name(skill));
  }

  if (const auto* statuses = reg.try_get<CombatStatuses>(entity))
    for (const auto& effect : statuses->effects)
      result.effects.push_back(std::string(effect.negative ? "- " : "+ ") + effect.name);
  if (const auto* buffs = reg.try_get<TimedBuffs>(entity))
    for (const auto& effect : buffs->effects)
      result.effects.push_back("+ " + std::string(fl::consumables::display_name(effect.kind)));
  if (reg.all_of<Poison>(entity)) result.effects.emplace_back("- Poison");
  if (reg.all_of<DireBleed>(entity)) result.effects.emplace_back("- Dire Bleed");
  if (reg.all_of<Freeze>(entity)) result.effects.emplace_back("- Frozen");
  return result;
}

} // namespace fl::mobile
