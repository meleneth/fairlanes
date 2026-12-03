#include "fl/presentation/combat_log.hpp"

#include <algorithm>
#include <array>
#include <entt/entity/handle.hpp>
#include <fmt/format.h>
#include "fl/ecs/components/equipment.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"

namespace fl::presentation {
namespace {
std::string player_name_tag_for(entt::handle target) {
  using fl::ecs::components::Equipment;
  using fl::ecs::components::PartyMember;
  using fl::loot::ArmorKind;

  auto& member = target.get<PartyMember>();
  auto& closet = member.closet();
  auto& reg = *target.registry();

  const std::array armor_slots{closet.chest, closet.helm,   closet.pants,   closet.belt,
                               closet.boots, closet.gloves, closet.sleeves, closet.cape};

  for (auto item : armor_slots) {
    if (item == entt::null || !reg.valid(item)) {
      continue;
    }

    const auto* equipment = reg.try_get<Equipment>(item);
    if (equipment == nullptr || !equipment->is_armor()) {
      continue;
    }

    switch (equipment->armor_kind()) {
    case ArmorKind::cloth: return "cloth_player_name";
    case ArmorKind::leather: return "leather_player_name";
    case ArmorKind::plate: return "plate_player_name";
    case ArmorKind::none: break;
    }
  }

  return "player_name";
}
} // namespace

std::string CombatLog::name_tag_for(entt::handle target) const {
  using fl::ecs::components::PartyMember;
  using fl::ecs::components::Stats;

  auto& target_stats = target.get<Stats>();

  if (target.any_of<PartyMember>()) {
    return fmt::format("[{}]({})", player_name_tag_for(target), target_stats.name_);
  }

  return fmt::format("[enemy_name]({})", target_stats.name_);
}


CombatLog::CombatLog(std::size_t capacity) : capacity_(std::max(std::size_t{1}, capacity)) {}
void CombatLog::append(std::string_view line, bool markup) {
  entries_.push_back(LogEntry{std::string{line}, markup});
  if (entries_.size() > capacity_) entries_.pop_front();
}
void CombatLog::append_markup(std::string_view line) { append(line, true); }
void CombatLog::append_plain(std::string_view line) { append(line, false); }
void CombatLog::clear() noexcept { entries_.clear(); }
void CombatLog::set_max_entries(std::size_t capacity) {
  capacity_ = std::max(std::size_t{1}, capacity);
  while (entries_.size() > capacity_) entries_.pop_front();
}
} // namespace fl::presentation
