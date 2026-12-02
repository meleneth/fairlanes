#include "character_view.hpp"
#include "widgets.hpp"
#include "fl/presentation/palette.hpp"

#include <entt/entity/registry.hpp>
#include <string>

#include "fl/context.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/combat_affinity.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/components/combat_resources.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/loot/equipment_slot.hpp"
#include "fl/skills/skill.hpp"

namespace fl::mobile {
void draw_character(SDL_Renderer* renderer, const fl::context::AccountReadCtx& account,
                    entt::entity entity, const ManagementLayout& c, std::string_view feedback) {
  clear_background(renderer);
  auto& reg = account.reg();
  const auto summary = c.character.summary;
  label(renderer, summary.x, summary.y, "CHARACTER");
  button(renderer, c.character.back, "Back to combat");
  if (!reg.valid(entity) || !reg.all_of<fl::ecs::components::Stats,
                                       fl::ecs::components::PartyMember>(entity)) {
    label(renderer, summary.x, summary.y + 36, "Character unavailable");
    
    return;
  }
  const auto& stats = reg.get<fl::ecs::components::Stats>(entity);
  const auto effective = fl::ecs::systems::effective_combat_stats(reg, entity);
  const auto& closet = reg.get<fl::ecs::components::PartyMember>(entity).closet();
  label(renderer, summary.x, summary.y + 24, stats.name_.substr(0, 42));
  if (const auto* xp = reg.try_get<fl::ecs::components::TrackXP>(entity)) {
    label(renderer, summary.x, summary.y + 40, "Level " + std::to_string(xp->level_) + " XP " +
        std::to_string(xp->xp_) + "/" + std::to_string(xp->next_level_at));
  }
  label(renderer, summary.x, summary.y + 56, "HP " + std::to_string(stats.hp_) + "/" +
      std::to_string(effective.max_hp) + " ATK " + std::to_string(effective.attack) +
      " ARM " + std::to_string(effective.armor));
  meter(renderer, {summary.x, summary.y + 72, summary.w, 6}, static_cast<float>(stats.hp_) /
      static_cast<float>(std::max(1, effective.max_hp)), theme::health);
  if (const auto* resources = reg.try_get<fl::ecs::components::CombatResources>(entity)) {
    const auto& a = resources->get(fl::resources::CombatResource::Adrenaline);
    const auto& r = resources->get(fl::resources::CombatResource::Reflexes);
    label(renderer, summary.x, summary.y + 88, "ADR " + std::to_string(a.current) + "/" +
        std::to_string(a.maximum) + " REF " + std::to_string(r.current) + "/" +
        std::to_string(r.maximum));
  }
  using Affinity=fl::primitives::CombatAffinity;
  constexpr std::array choices{Affinity::Cloth,Affinity::Leather,Affinity::Plate};
  const auto* active=reg.try_get<fl::ecs::components::ActiveCombatAffinity>(entity);
  label(renderer,c.character.equipment.x,c.character.equipment.y,
    feedback.empty() ? std::string_view{"ARMOR AFFINITY (town)"} : feedback);
  for(std::size_t i=0;i<choices.size();++i)
    button(renderer,c.affinities[i],fl::primitives::to_string(choices[i]),
      active && active->value==choices[i]);
  std::size_t slot_index = 0;
  static_assert(equipment_slots == fl::loot::kEquipmentSlots.size());
  for (const auto slot : fl::loot::kEquipmentSlots) {
    const auto item = closet.equipped_item(slot);
    const auto* gear = reg.valid(item) ? reg.try_get<fl::ecs::components::Equipment>(item) : nullptr;
    const auto bounds = c.slots[slot_index++];
    const float y = bounds.y;
    fill(renderer, bounds, theme::card);
    label(renderer, bounds.x + 4, y + 3, fl::ecs::components::to_string(slot));
    const auto rgb=gear ? fl::presentation::color_at(gear->palette_index()) : fl::presentation::RgbColor{theme::text.r,theme::text.g,theme::text.b};
    label(renderer, bounds.x + 108, y + 3, gear ? std::string(gear->name()).substr(0, 29) : "--",
          {rgb.red,rgb.green,rgb.blue});
  }
  label(renderer, c.character.skills.x, c.character.skills.y + 4, "EQUIPPED SKILLS");
  button(renderer, c.manage, "Manage");
  float y = c.character.skills.y + 24;
  for (const auto& skill : closet.skill_slots) {
    label(renderer, c.character.skills.x, y, skill ? std::string(fl::skills::display_name(*skill)).substr(0, 42) : "--");
    y += 16;
  }
  
}
} // namespace fl::mobile
