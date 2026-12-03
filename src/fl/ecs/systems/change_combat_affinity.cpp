#include "fl/ecs/systems/change_combat_affinity.hpp"

#include <algorithm>

#include "fl/ecs/components/combat_affinity.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/primitives/party_data.hpp"

namespace fl::ecs::systems {

AffinityChangeResult ChangeCombatAffinity::commit(fl::context::PartyCtx& ctx, entt::entity member,
                                                  fl::primitives::CombatAffinity affinity) {
  using Affinity = fl::primitives::CombatAffinity;
  if ((affinity != Affinity::Cloth && affinity != Affinity::Leather && affinity != Affinity::Plate) ||
      !ctx.reg().valid(member) ||
      ctx.reg().try_get<fl::ecs::components::PartyMember>(member) == nullptr)
    return AffinityChangeResult::NotAMember;
  const auto found = std::ranges::find_if(ctx.party_data().members(), [member](const auto& entry) {
    return entry.member_id() == member;
  });
  if (found == ctx.party_data().members().end()) return AffinityChangeResult::NotAMember;
  if (!ctx.party_data().at_encounter_boundary()) return AffinityChangeResult::NotInTown;

  auto& active = ctx.reg().get_or_emplace<fl::ecs::components::ActiveCombatAffinity>(member);
  if (active.value == affinity) return AffinityChangeResult::Unchanged;
  active.value = affinity;
  ctx.bus().emit(fl::events::CombatAffinityChanged{member});
  ctx.log().append_plain(std::string(found->name()) + " changed armor affinity to " +
                         std::string(fl::primitives::to_string(affinity)) + ".");
  return AffinityChangeResult::Changed;
}

} // namespace fl::ecs::systems
