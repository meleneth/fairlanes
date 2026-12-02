#include "fl/widgets/character_overlay.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include <ftxui/dom/elements.hpp>

#include "fl/ecs/components/combat_affinity.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/combat_resources.hpp"
#include "fl/ecs/components/consumable.hpp"
#include "fl/ecs/components/timed_buffs.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/ecs/systems/combat_resource_system.hpp"
#include "fl/loot/equipment_slot.hpp"
#include "fl/loot/equipment_stat_policy.hpp"
#include "fl/lospec500.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/skills/skill_definition.hpp"
#include "fl/skills/skill_scaling.hpp"
#include "fl/widgets/equipment_label.hpp"

namespace fl::widgets {

CharacterOverlay::CharacterOverlay(fl::context::AccountReadCtx ctx, std::size_t party_index,
                                   fl::presentation::PartyInteraction events)
    : ctx_(ctx), party_index_(party_index), intents_(events.intents),
      affinity_outcome_(events.outcomes.subscribe<fl::events::CombatAffinityResolved>(
          [this](const auto& result) {
            const auto& members = ctx_.account_data().party(party_index_).members();
            if (member_index_ >= members.size() || result.member != members[member_index_].member_id())
              return;
            using Outcome = fl::events::CombatAffinityOutcome;
            switch (result.outcome) {
            case Outcome::Changed:
              message_ = "Affinity changed; compatible inventory was reevaluated.";
              break;
            case Outcome::NotInTown:
              message_ = "Town only: affinity cannot change during an active encounter or raid.";
              break;
            case Outcome::Unchanged: message_ = "That affinity is already active."; break;
            case Outcome::NotAMember: message_ = "Affinity change is unavailable for this character."; break;
            }
          })) {}

bool CharacterOverlay::OnEvent(ftxui::Event event) {
  auto& parties = ctx_.account_data().parties();
  if (party_index_ >= parties.size() || parties[party_index_].members().empty()) return true;
  auto& party = parties[party_index_];
  if (event == ftxui::Event::ArrowLeft) {
    member_index_ = (member_index_ + party.members().size() - 1) % party.members().size();
    return true;
  }
  if (event == ftxui::Event::ArrowRight) {
    member_index_ = (member_index_ + 1) % party.members().size();
    return true;
  }
  fl::primitives::CombatAffinity affinity;
  if (event == ftxui::Event::Character("1"))
    affinity = fl::primitives::CombatAffinity::Cloth;
  else if (event == ftxui::Event::Character("2"))
    affinity = fl::primitives::CombatAffinity::Leather;
  else if (event == ftxui::Event::Character("3"))
    affinity = fl::primitives::CombatAffinity::Plate;
  else
    return true;
  member_index_ = std::min(member_index_, party.members().size() - 1);
  const auto member = party.members()[member_index_].member_id();
  intents_.publish(fl::events::CombatAffinityRequested{member, affinity});
  return true;
}

ftxui::Element CharacterOverlay::Render() {
  using namespace ftxui;
  auto& parties = ctx_.account_data().parties();
  if (party_index_ >= parties.size() || parties[party_index_].members().empty())
    return window(text("Character management"), text("No selected party members.")) | center;
  auto& party = parties[party_index_];
  member_index_ = std::min(member_index_, party.members().size() - 1);
  const auto& data = party.members()[member_index_];
  const auto member = data.member_id();
  auto& reg = ctx_.reg();
  const auto& assignment = reg.get<fl::ecs::components::PartyMember>(member);
  const auto& xp = reg.get<fl::ecs::components::TrackXP>(member);
  const auto active = reg.get<fl::ecs::components::ActiveCombatAffinity>(member).value;
  const auto stats = fl::ecs::systems::effective_combat_stats(reg, member);

  Elements skills;
  for (std::size_t index = 0; index < assignment.closet().skill_slots.size(); ++index) {
    const auto& slot = assignment.closet().skill_slots[index];
    if (!slot) {
      skills.push_back(text(index == 0 ? "Observe: --" : "Skill: --") | dim);
      continue;
    }
    const auto& def = fl::skills::definition(*slot);
    const auto current =
        fl::skills::evaluate_scaling(reg, member, def.scaling, def.scaling.base_effect, *slot);
    const auto eligibility = fl::ecs::systems::CombatResourceSystem::eligibility(reg, member, *slot);
    skills.push_back(paragraph((index == 0 ? "Observe: " : "Skill: ") +
                               fl::skills::display_name(*slot) + " | " +
                               std::string(fl::skills::to_string(def.scaling.dimension)) + " | " +
                               fl::skills::describe_scaling(def.scaling) + " | current numeric " +
                               std::to_string(current.total) + " | " +
                               fl::skills::describe_resource_policy(def.resources) +
                               (eligibility.eligible ? " | READY"
                                                    : " | UNAVAILABLE: " + eligibility.reason)));
  }
  Elements learned_skills;
  for (const auto skill : data.grimoire().known_skills()) {
    const auto& def = fl::skills::definition(skill);
    const auto current =
        fl::skills::evaluate_scaling(reg, member, def.scaling, def.scaling.base_effect, skill);
    const auto eligibility = fl::ecs::systems::CombatResourceSystem::eligibility(reg, member, skill);
    learned_skills.push_back(paragraph("Available: " + fl::skills::display_name(skill) + " | " +
                                       std::string(fl::skills::to_string(def.scaling.dimension)) +
                                       " | " + fl::skills::describe_scaling(def.scaling) +
                                       " | current numeric " + std::to_string(current.total) +
                                       " | " + fl::skills::describe_resource_policy(def.resources) +
                                       (eligibility.eligible ? " | READY"
                                                            : " | UNAVAILABLE: " + eligibility.reason)));
  }

  Elements resource_lines;
  if (const auto* resources = reg.try_get<fl::ecs::components::CombatResources>(member)) {
    for (const auto resource : fl::resources::kCombatResources) {
      const auto& pool = resources->get(resource);
      resource_lines.push_back(text(std::string(fl::resources::display_name(resource)) + " " +
                                    std::to_string(pool.current) + "/" +
                                    std::to_string(pool.maximum)));
    }
  }
  if (const auto* buffs = reg.try_get<fl::ecs::components::TimedBuffs>(member)) {
    for (const auto& effect : buffs->effects) {
      resource_lines.push_back(text("BUFF " +
                                    std::string(fl::consumables::display_name(effect.kind)) +
                                    " +" + std::to_string(effect.magnitude) + " | " +
                                    std::to_string(effect.remaining_beats /
                                                   fl::primitives::WorldClock::kBeatsPerSecond) +
                                    "s remaining"));
    }
  }
  for (const auto item : party.items()) {
    if (const auto* consumable = reg.try_get<fl::ecs::components::Consumable>(item))
      resource_lines.push_back(text("ITEM " +
                                    std::string(fl::consumables::display_name(consumable->kind)) +
                                    " ×" + std::to_string(consumable->quantity)));
  }

  Elements gear;
  for (const auto slot : fl::loot::kEquipmentSlots) {
    const auto item = assignment.closet().equipped_item(slot);
    std::string line = std::string(fl::ecs::components::to_string(slot)) + ": ";
    if (!reg.valid(item)) {
      gear.push_back(text(line + "--") | dim);
      continue;
    }
    const auto& equipment = reg.get<fl::ecs::components::Equipment>(item);
    const bool compatible = !equipment.is_armor() ||
                            (active == fl::primitives::CombatAffinity::Cloth &&
                             equipment.armor_kind() == fl::loot::ArmorKind::cloth) ||
                            (active == fl::primitives::CombatAffinity::Leather &&
                             equipment.armor_kind() == fl::loot::ArmorKind::leather) ||
                            (active == fl::primitives::CombatAffinity::Plate &&
                             equipment.armor_kind() == fl::loot::ArmorKind::plate);
    line += std::string(equipment.name()) + " " + equipment_modifier_text(equipment) +
            " | tier level " + std::to_string(fl::loot::equipment_minimum_level(equipment.tier())) +
            (compatible ? " | compatible" : " | transition gear");
    gear.push_back(paragraph(line));
  }

  auto body = vbox(
      {text("←/→ character   1 Cloth (control)   2 Leather (ranged)   3 Plate (brawling)   Esc "
            "close") |
           bold,
       separator(),
       text(std::string(party.name()) + " — " + data.name() + " — Level " +
            std::to_string(xp.level_) + " — " + std::string(fl::primitives::to_string(active))) |
           bold,
       text("Effective: ATK " + std::to_string(stats.attack) + "  ARM " +
            std::to_string(stats.armor) + "  HP " + std::to_string(stats.max_hp) +
            "  Resist P/M/F/I/L " + std::to_string(stats.resistances.physical) + "/" +
            std::to_string(stats.resistances.magical) + "/" +
            std::to_string(stats.resistances.fire) + "/" + std::to_string(stats.resistances.ice) +
            "/" + std::to_string(stats.resistances.lightning)),
       separator(), vbox(std::move(resource_lines)), separator(), vbox(std::move(skills)),
       vbox(std::move(learned_skills)), separator(),
       vbox(std::move(gear)), separator(),
       paragraph(message_.empty() ? "Affinity changes are immediate only at a town encounter "
                                    "boundary; combat remains live behind this overlay."
                                  : message_)});
  return window(text("Character skills & equipment"), std::move(body)) |
         size(WIDTH, LESS_THAN, 110) | size(HEIGHT, LESS_THAN, 40) |
         bgcolor(fl::lospec500::color_at(0)) | clear_under | center;
}

} // namespace fl::widgets
