#include "equipment_view.hpp"
#include "widgets.hpp"
#include "fl/context.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/loot/equipment_stat_policy.hpp"
#include <entt/entity/registry.hpp>
#include <string>

namespace fl::mobile {
using fl::ecs::components::Equipment;
std::vector<entt::entity> matching_equipment(const fl::context::AccountCtx& account,
    const fl::primitives::PartyData& party, fl::loot::EquipmentSlot slot) {
  std::vector<entt::entity> result;
  for (const auto item : party.items()) {
    if (!account.reg().valid(item)) continue;
    const auto* gear = account.reg().try_get<Equipment>(item);
    if (gear && gear->slot() == slot) result.push_back(item);
  }
  return result;
}
namespace {
std::string stats_text(const Equipment* gear) {
  return gear ? "ATK " + std::to_string(gear->attack()) + " ARM " +
      std::to_string(gear->armor()) + " HP " + std::to_string(gear->max_hp()) : "Empty";
}
std::string delta_text(const Equipment& gear, const Equipment* old) {
  const auto delta = [](int value) { return (value > 0 ? "+" : "") + std::to_string(value); };
  return "ATK " + delta(gear.attack() - (old ? old->attack() : 0)) +
      " ARM " + delta(gear.armor() - (old ? old->armor() : 0)) +
      " HP " + delta(gear.max_hp() - (old ? old->max_hp() : 0));
}
}
void draw_equipment(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
    entt::entity member, fl::loot::EquipmentSlot slot,
    const std::vector<entt::entity>& items, std::size_t page, std::string_view feedback) {
  SDL_SetRenderDrawColor(renderer, 17, 26, 34, 255);
  SDL_RenderClear(renderer);
  auto& reg = account.reg();
  label(renderer, 8, 12, "EQUIPMENT / " + std::string(fl::ecs::components::to_string(slot)));
  button(renderer, back_button, "Back to character");
  if (!reg.valid(member) || !reg.all_of<fl::ecs::components::PartyMember>(member)) {
    SDL_RenderPresent(renderer);
    return;
  }
  const auto current = reg.get<fl::ecs::components::PartyMember>(member).closet().equipped_item(slot);
  const auto* old = reg.valid(current) ? reg.try_get<Equipment>(current) : nullptr;
  const auto* xp = reg.try_get<fl::ecs::components::TrackXP>(member);
  label(renderer, 8, 36, "Currently equipped:");
  label(renderer, 8, 52, old ? std::string(old->name()).substr(0, 42) : "--");
  label(renderer, 8, 68, stats_text(old));
  label(renderer, 8, 88, feedback.empty() ? "Tap an eligible item to equip." : feedback);
  if (items.empty()) label(renderer, 8, 126, "No matching inventory items.");
  const auto start = page * inventory_page_size;
  for (std::size_t i = 0; i < inventory_page_size && start + i < items.size(); ++i) {
    const auto item = items[start + i];
    if (!reg.valid(item)) continue;
    const auto* gear = reg.try_get<Equipment>(item);
    if (!gear) continue;
    const bool eligible = xp && fl::loot::can_equip(*gear, xp->level_);
    const auto bounds = inventory_row(i);
    fill(renderer, bounds, eligible ? Color{30, 64, 55} : Color{40, 44, 48});
    label(renderer, 14, bounds.y + 5, std::string(gear->name()).substr(0, 41));
    label(renderer, 14, bounds.y + 18, delta_text(*gear, old));
    label(renderer, 14, bounds.y + 31, eligible ? "Tap to equip" :
          "Requires level " + std::to_string(fl::loot::equipment_minimum_level(gear->tier())));
  }
  button(renderer, previous_page_button, "Previous", false, page > 0);
  button(renderer, next_page_button, "Next", false, start + inventory_page_size < items.size());
  label(renderer, 132, 536, "Page " + std::to_string(page + 1));
  SDL_RenderPresent(renderer);
}
} // namespace fl::mobile
