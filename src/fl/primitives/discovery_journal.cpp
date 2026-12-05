#include "fl/primitives/discovery_journal.hpp"

#include <algorithm>

#include "fl/ecs/components/monster_identity.hpp"
#include "fl/generated/monster_content.hpp"
#include "fl/presentation/combat_visual_events.hpp"

namespace fl::primitives {

void DiscoveryJournal::encounter(fl::monster::MonsterKind kind) {
  monsters_.try_emplace(kind);
}

void DiscoveryJournal::witness(fl::skills::SkillKey skill,
                               std::optional<fl::monster::MonsterKind> monster) {
  skills_.insert(skill.base);
  if (monster) monsters_[*monster].witness(skill);
}

const fl::skills::Grimoire* DiscoveryJournal::monster_grimoire(
    fl::monster::MonsterKind kind) const noexcept {
  const auto found = monsters_.find(kind);
  return found == monsters_.end() ? nullptr : &found->second;
}

bool DiscoveryJournal::knows(fl::skills::SkillId skill) const {
  return skills_.contains(skill);
}

std::vector<std::optional<fl::skills::SkillId>>
DiscoveryJournal::skill_slots(fl::monster::MonsterKind kind) const {
  std::vector<std::optional<fl::skills::SkillId>> slots;
  const auto found = monsters_.find(kind);
  if (found == monsters_.end()) {
    return slots;
  }
  for (auto skill : fl::monster::generated_content::known_skills(kind)) {
    const auto witnessed = found->second.witnessed_skills();
    const bool seen = std::ranges::any_of(witnessed, [skill](auto key) { return key.base == skill; });
    slots.push_back(seen ? std::optional{skill} : std::nullopt);
  }
  return slots;
}

void DiscoveryJournalListener::bind(fl::events::PartyBus& bus) {
  listeners_.emplace_back(
      bus, std::in_place_type<fl::events::MonsterEncountered>,
      [this](const fl::events::MonsterEncountered& event) { journal_.encounter(event.kind); });
  listeners_.emplace_back(
      bus, std::in_place_type<fl::events::SkillWitnessed>,
      [this](const fl::events::SkillWitnessed& event) {
        const auto* identity = reg_.try_get<fl::ecs::components::MonsterIdentity>(event.user);
        journal_.witness(event.skill, identity ? std::optional{identity->kind} : std::nullopt);
        if (identity) fl::presentation::record_combatant_details_changed(reg_, event.user);
      });
}

} // namespace fl::primitives
