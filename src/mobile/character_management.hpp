#pragma once
#include "fl/presentation/session_context.hpp"
#include "fl/events/party_bus.hpp"
#include "fl/primitives/account_data.hpp"
#include <array>
#include "equipment_view.hpp"
#include "progression_view.hpp"
#include "pagination.hpp"
#include "selection.hpp"
#include "navigation.hpp"

namespace fl::mobile {
class CharacterManagement {
public:
  entt::entity inspected = entt::null;
  fl::loot::EquipmentSlot slot = fl::loot::EquipmentSlot::mainhand;
  Pagination item_pages;
  Pagination skill_pages;
  std::vector<entt::entity> displayed_items;
  std::vector<fl::skills::SkillKey> displayed_skills;
  Selection<fl::skills::SkillKey> chosen_skill;
  std::string feedback;

  void clear_lists() {
    displayed_items.clear();
    displayed_skills.clear();
  }
  void refresh_skills(const fl::context::AccountReadCtx& account) {
    displayed_skills = known_skills(account, inspected);
    skill_pages.refresh(displayed_skills.size(), skill_page_size);
    chosen_skill.validate([&](const auto& skill) {
      return std::find(displayed_skills.begin(), displayed_skills.end(), skill) != displayed_skills.end();
    });
  }
  void resolve(const fl::events::SkillEquipResolved& event) {
    if (event.member == inspected)
      feedback = event.accepted ? "Skills updated." : "Skill change rejected.";
  }
  void resolve(const fl::events::EquipmentEquipResolved& event) {
    if (event.member != inspected) return;
    feedback = event.accepted ? "Equipment updated." : "Equip rejected.";
    displayed_items.clear();
  }
  void resolve(const fl::events::CombatAffinityResolved& event) {
    if (event.member != inspected) return;
    using Outcome = fl::events::CombatAffinityOutcome;
    switch (event.outcome) {
    case Outcome::Changed: feedback = "Affinity updated."; break;
    case Outcome::Unchanged: feedback = "Already active."; break;
    case Outcome::NotInTown: feedback = "Affinity: town only."; break;
    case Outcome::NotAMember: feedback = "Character unavailable."; break;
    }
  }

  bool handle(Action action, const fl::context::AccountReadCtx& account,
              std::size_t selected, const fl::presentation::PartyIntents& intents,
              Navigation& navigation, std::size_t first) {
    const auto& parties = account.account_data().parties();
    switch (action.kind) {
    case ActionKind::OpenSkills:
      skill_pages.reset();
      chosen_skill.clear();
      displayed_skills.clear();
      feedback.clear();
      navigation.open<Screen::Skills>();
      return true;
    case ActionKind::ChooseSkill:
      if (first + action.party < displayed_skills.size()) {
        chosen_skill.choose(displayed_skills[first + action.party]);
        feedback.clear();
      }
      return true;
    case ActionKind::EquipSkill:
    case ActionKind::UnequipSkill:
      if (chosen_skill.value() && selected < parties.size()) {
        intents.publish(fl::events::SkillEquipRequested{
            inspected, *chosen_skill.value(), action.kind == ActionKind::EquipSkill});
      }
      return true;
    case ActionKind::SetAffinity: {
      using Affinity=fl::primitives::CombatAffinity;
      constexpr std::array choices{Affinity::Cloth, Affinity::Leather, Affinity::Plate};
      if (selected < parties.size() && action.party < choices.size())
        intents.publish(fl::events::CombatAffinityRequested{inspected, choices[action.party]});
      return true;
    }
    case ActionKind::InspectDetails:
      feedback.clear();
      navigation.open<Screen::Character>();
      return true;
    case ActionKind::SelectSlot:
    case ActionKind::InspectEquipment:
      slot = action.kind == ActionKind::InspectEquipment ? fl::loot::EquipmentSlot::chest
                                                         : fl::loot::kEquipmentSlots[action.party];
      item_pages.reset();
      feedback.clear();
      displayed_items.clear();
      navigation.open<Screen::Equipment>();
      return true;
    case ActionKind::EquipItem:
      if (selected < parties.size() && first + action.party < displayed_items.size()) {
        intents.publish(fl::events::EquipmentEquipRequested{
            inspected, slot, displayed_items[first + action.party]});
      }
      return true;
    default: return false;
    }
  }
};
}
