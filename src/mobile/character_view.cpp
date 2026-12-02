#include "character_view.hpp"
#include "widgets.hpp"

#include <entt/entity/registry.hpp>
#include <string>

#include "fl/context.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/components/combat_resources.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/loot/equipment_slot.hpp"
#include "fl/skills/skill.hpp"

namespace fl::mobile {
void draw_character(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
                    entt::entity entity) {
  SDL_SetRenderDrawColor(renderer, 17, 26, 34, 255);
  SDL_RenderClear(renderer);
  auto& reg = account.reg();
  label(renderer, 8, 12, "CHARACTER");
  button(renderer, back_button, "Back to combat");
  if (!reg.valid(entity) || !reg.all_of<fl::ecs::components::Stats,
                                       fl::ecs::components::PartyMember>(entity)) {
    label(renderer, 8, 48, "Character unavailable");
    SDL_RenderPresent(renderer);
    return;
  }
  const auto& stats = reg.get<fl::ecs::components::Stats>(entity);
  const auto effective = fl::ecs::systems::effective_combat_stats(reg, entity);
  const auto& closet = reg.get<fl::ecs::components::PartyMember>(entity).closet();
  label(renderer, 8, 36, stats.name_.substr(0, 42));
  if (const auto* xp = reg.try_get<fl::ecs::components::TrackXP>(entity)) {
    label(renderer, 8, 52, "Level " + std::to_string(xp->level_) + " XP " +
        std::to_string(xp->xp_) + "/" + std::to_string(xp->next_level_at));
  }
  label(renderer, 8, 68, "HP " + std::to_string(stats.hp_) + "/" +
      std::to_string(effective.max_hp) + " ATK " + std::to_string(effective.attack) +
      " ARM " + std::to_string(effective.armor));
  meter(renderer, {8, 84, 344, 6}, static_cast<float>(stats.hp_) /
      static_cast<float>(std::max(1, effective.max_hp)), {112, 190, 117});
  if (const auto* resources = reg.try_get<fl::ecs::components::CombatResources>(entity)) {
    const auto& a = resources->get(fl::resources::CombatResource::Adrenaline);
    const auto& r = resources->get(fl::resources::CombatResource::Reflexes);
    label(renderer, 8, 100, "ADR " + std::to_string(a.current) + "/" +
        std::to_string(a.maximum) + " REF " + std::to_string(r.current) + "/" +
        std::to_string(r.maximum));
  }
  label(renderer, 8, 122, "EQUIPMENT (tap slot)");
  std::size_t slot_index = 0;
  static_assert(equipment_slots == fl::loot::kEquipmentSlots.size());
  for (const auto slot : fl::loot::kEquipmentSlots) {
    const auto item = closet.equipped_item(slot);
    const auto* gear = reg.valid(item) ? reg.try_get<fl::ecs::components::Equipment>(item) : nullptr;
    const auto bounds = equipment_row(slot_index++);
    const float y = bounds.y;
    fill(renderer, bounds, {30, 43, 55});
    label(renderer, 12, y + 5, fl::ecs::components::to_string(slot));
    label(renderer, 116, y + 5, gear ? std::string(gear->name()).substr(0, 29) : "--");
  }
  label(renderer, 8, 444, "EQUIPPED SKILLS");
  button(renderer, skills_button, "Manage");
  float y = 460;
  for (const auto& skill : closet.skill_slots) {
    label(renderer, 8, y, skill ? std::string(fl::skills::display_name(*skill)).substr(0, 42) : "--");
    y += 19;
  }
  SDL_RenderPresent(renderer);
}
} // namespace fl::mobile
