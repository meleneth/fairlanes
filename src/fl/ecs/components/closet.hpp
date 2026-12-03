#pragma once

#include <array>
#include <cstdlib>
#include <optional>

#include <entt/entity/entity.hpp>

#include "fl/loot/equipment_slot.hpp"
#include "fl/loot/armor_kind.hpp"
#include "fl/skills/skill.hpp"

namespace fl::ecs::components {

struct Closet {
  static constexpr int kSkillSlotCount = 5;

  entt::entity chest;
  entt::entity helm;
  entt::entity pants;
  entt::entity belt;
  entt::entity boots;
  entt::entity gloves;
  entt::entity sleeves;
  entt::entity cape;

  entt::entity necklace;
  entt::entity ring_1;
  entt::entity ring_2;

  entt::entity mainhand;
  entt::entity offhand;

  entt::entity knife;

  std::array<std::optional<fl::skills::SkillKey>, kSkillSlotCount> skill_slots;

  std::array<bool, kSkillSlotCount> skill_locks{};

  Closet();
  bool set_skill_lock(std::size_t slot, bool locked) noexcept {
    if (slot == 0 || slot >= skill_slots.size() || !skill_slots[slot]) return false;
    skill_locks[slot] = locked;
    return true;
  }
  [[nodiscard]] bool skill_locked(std::size_t slot) const noexcept {
    return slot < skill_locks.size() && skill_locks[slot];
  }

  [[nodiscard]] bool has_equipped_skill(fl::skills::SkillKey skill) const noexcept;
  [[nodiscard]] bool has_open_skill_slot() const noexcept;
  bool equip_skill(fl::skills::SkillKey skill) noexcept;
  bool unequip_skill(fl::skills::SkillKey skill) noexcept;

  [[nodiscard]] entt::entity equipped_item(fl::loot::EquipmentSlot slot) const noexcept;
  [[nodiscard]] entt::entity& equipped_item(fl::loot::EquipmentSlot slot);

  bool empty() const;

  void remember_armor(fl::loot::ArmorKind kind, fl::loot::EquipmentSlot slot, entt::entity item);
  [[nodiscard]] std::optional<entt::entity> remembered_armor(
      fl::loot::ArmorKind kind, fl::loot::EquipmentSlot slot) const;

private:
  // Borrowed item IDs. Inventory ownership and eligibility are checked on restore.
  std::array<std::array<std::optional<entt::entity>, 8>, 4> armor_sets_{};
};

} // namespace fl::ecs::components
