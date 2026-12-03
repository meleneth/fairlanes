#include "fl/skills/skill_selection.hpp"

#include <array>
#include <optional>
#include <type_traits>
#include <vector>

#include "fl/ecs/components/closet.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/skill_slots.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/systems/combat_status_system.hpp"
#include "fl/ecs/systems/combat_resource_system.hpp"
#include "fl/primitives/random_hub.hpp"
#include "fl/skills/skill_definition.hpp"

namespace fl::skills {
namespace {

using EquippedSkills =
    std::array<std::optional<SkillKey>, fl::ecs::components::Closet::kSkillSlotCount>;

bool is_random_combat_skill(SkillKey skill) noexcept {
  for (const auto candidate : random_combat_skills()) {
    if (candidate.base == skill.base) {
      return true;
    }
  }
  return false;
}

const EquippedSkills* equipped_skills_for(entt::registry& reg, entt::entity actor) {
  if (const auto* member = reg.try_get<fl::ecs::components::PartyMember>(actor)) {
    return &member->closet().skill_slots;
  }

  if (const auto* slots = reg.try_get<fl::ecs::components::SkillSlots>(actor)) {
    return &slots->slots;
  }

  return nullptr;
}

} // namespace

bool target_meets_skill_requirements(entt::registry& reg, entt::entity target, SkillKey skill) {
  const auto* stats = reg.try_get<fl::ecs::components::Stats>(target);
  if (!stats || stats->hp_ <= 0) return false;
  const auto status = definition(skill).consumes_status;
  return !status || fl::ecs::systems::CombatStatusSystem::has_status(reg, target, *status);
}

SkillKey choose_skill(entt::registry& reg, fl::primitives::RandomHub& rng, entt::entity actor) {
  const auto* equipped_skills = equipped_skills_for(reg, actor);
  if (equipped_skills == nullptr) {
    return SkillKey{SkillId::Thump};
  }

  std::vector<SkillKey> known_combat_skills;
  for (const auto equipped : *equipped_skills) {
    if (equipped.has_value() && is_random_combat_skill(*equipped) &&
        fl::ecs::systems::CombatStatusSystem::can_use_skill(reg, actor, *equipped)) {
      if (!fl::ecs::systems::CombatResourceSystem::eligibility(reg, actor, *equipped).eligible)
        continue;
      known_combat_skills.push_back(*equipped);
    }
  }

  if (known_combat_skills.empty()) {
    for (const auto skill : *equipped_skills)
      if (skill && skill->base == SkillId::Observe) return *skill;
    return SkillKey{SkillId::Observe};
  }

  auto rs = rng.stream("encounter/choose-skill",
                       static_cast<std::underlying_type_t<entt::entity>>(actor));
  return known_combat_skills[static_cast<std::size_t>(
      rs.random_index(static_cast<int>(known_combat_skills.size())))];
}

} // namespace fl::skills
