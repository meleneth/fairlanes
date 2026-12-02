#pragma once

#include "character_management.hpp"
#include "story_management.hpp"
#include "tower_management.hpp"

namespace fl::mobile {

class OutcomeWiring {
public:
  void bind_party(const fl::presentation::PartyOutcomes& events, CharacterManagement& character,
                  TowerManagement& tower) {
    equipment_ = events.subscribe<fl::events::EquipmentEquipResolved>(
        [&character](const auto& event) { character.resolve(event); });
    skill_ = events.subscribe<fl::events::SkillEquipResolved>(
        [&character](const auto& event) { character.resolve(event); });
    affinity_ = events.subscribe<fl::events::CombatAffinityResolved>(
        [&character](const auto& event) { character.resolve(event); });
    tower_ = events.subscribe<fl::events::TowerSelectionResolved>(
        [&tower](const auto& event) { tower.resolve(event); });
  }

  void bind_story(const fl::presentation::StoryOutcomes& events, StoryManagement& story,
                  Navigation& navigation) {
    dialogue_ = events.subscribe<fl::events::DialogueResolved>(
        [&story, &navigation](const auto& event) { story.resolve(event, navigation); });
  }

private:
  fl::events::PartyBus::Subscription<fl::events::EquipmentEquipResolved> equipment_;
  fl::events::PartyBus::Subscription<fl::events::SkillEquipResolved> skill_;
  fl::events::PartyBus::Subscription<fl::events::CombatAffinityResolved> affinity_;
  fl::events::PartyBus::Subscription<fl::events::TowerSelectionResolved> tower_;
  fl::events::StoryBus::Subscription<fl::events::DialogueResolved> dialogue_;
};

} // namespace fl::mobile
