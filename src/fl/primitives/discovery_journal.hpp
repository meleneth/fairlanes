#pragma once

#include <map>
#include <optional>
#include <set>
#include <vector>

#include "fl/events/party_bus.hpp"
#include "fl/skills/grimoire.hpp"

namespace fl::primitives {

// Owned by the game, shared across its accounts. No character learning state.
class DiscoveryJournal {
public:
  void encounter(fl::monster::MonsterKind kind);
  void witness(fl::skills::SkillKey skill,
               std::optional<fl::monster::MonsterKind> monster = std::nullopt);
  const fl::skills::Grimoire* monster_grimoire(fl::monster::MonsterKind kind) const noexcept;
  bool knows(fl::skills::SkillId skill) const;
  const auto& monsters() const noexcept {
    return monsters_;
  }
  std::vector<std::optional<fl::skills::SkillId>> skill_slots(fl::monster::MonsterKind kind) const;

private:
  std::map<fl::monster::MonsterKind, fl::skills::Grimoire> monsters_;
  std::set<fl::skills::SkillId> skills_;
};

// The owner must destroy this before the journal, registry, and subscribed
// buses.
class DiscoveryJournalListener {
public:
  DiscoveryJournalListener(DiscoveryJournal& journal, entt::registry& reg)
      : journal_(journal), reg_(reg) {}
  void bind(fl::events::PartyBus& bus);

private:
  DiscoveryJournal& journal_;
  entt::registry& reg_;
  std::vector<fl::events::ScopedPartyListener> listeners_;
};

} // namespace fl::primitives
