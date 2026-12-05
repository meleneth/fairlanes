#pragma once
#include <array>
#include <cstddef>
#include <entt/entity/entity.hpp>
#include <entt/entity/registry.hpp>
#include "fl/context.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/primitives/encounter_data.hpp"
#include "battlefield_visuals.hpp"
#include "fl/presentation/palette.hpp"
#include "fl/loot/equipment_slot.hpp"
#include "fl/presentation/combat_animation_timeline.hpp"
#include "fl/ecs/components/monster_identity.hpp"
#include <optional>
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/equipment.hpp"
#include <string_view>

namespace fl::mobile {
inline constexpr std::size_t battlefield_capacity=6;
enum class ArmorVisual { Bare, Cloth, Leather, Plate };
enum class HandVisual { Empty, Blade, Axe, Staff, Bow, Shield, Focus };
struct EquipmentAppearance {
  ArmorVisual head{}, chest{}, boots{}, sleeves{};
  HandVisual mainhand{}, offhand{};
  bool cape{};
  std::array<std::optional<fl::presentation::RgbColor>,fl::loot::kEquipmentSlots.size()> colors{};
  [[nodiscard]] std::optional<fl::presentation::RgbColor> color(fl::loot::EquipmentSlot slot) const {
    for(std::size_t i=0;i<fl::loot::kEquipmentSlots.size();++i)
      if(fl::loot::kEquipmentSlots[i]==slot) return colors[i];
    return std::nullopt;
  }
  std::array<fl::loot::Tier,fl::loot::kEquipmentSlots.size()> tiers{};
  [[nodiscard]] fl::loot::Tier tier(fl::loot::EquipmentSlot slot) const {
    for(std::size_t i=0;i<fl::loot::kEquipmentSlots.size();++i)
      if(fl::loot::kEquipmentSlots[i]==slot) return tiers[i];
    return fl::loot::Tier::worn;
  }
  void replace(fl::loot::EquipmentSlot slot, const EquipmentAppearance& source) {
    using Slot = fl::loot::EquipmentSlot;
    switch (slot) {
      case Slot::helm: head = source.head; break;
      case Slot::chest: chest = source.chest; break;
      case Slot::boots: boots = source.boots; break;
      case Slot::sleeves: sleeves = source.sleeves; break;
      case Slot::mainhand: mainhand = source.mainhand; break;
      case Slot::offhand: offhand = source.offhand; break;
      case Slot::cape: cape = source.cape; break;
      default: break;
    }
    for (std::size_t index = 0; index < fl::loot::kEquipmentSlots.size(); ++index) {
      if (fl::loot::kEquipmentSlots[index] != slot) continue;
      colors[index] = source.colors[index];
      tiers[index] = source.tiers[index];
      break;
    }
  }

  bool operator==(const EquipmentAppearance&) const = default;
};
inline ArmorVisual armor_visual(const fl::ecs::components::Equipment* item) {
  if(!item) return ArmorVisual::Bare;
  switch(item->armor_kind()) {
  case fl::loot::ArmorKind::cloth: return ArmorVisual::Cloth;
  case fl::loot::ArmorKind::leather: return ArmorVisual::Leather;
  case fl::loot::ArmorKind::plate: return ArmorVisual::Plate;
  case fl::loot::ArmorKind::none: return ArmorVisual::Bare;
  }
  return ArmorVisual::Bare;
}
// Equipment currently exposes slot and display name, not a retained weapon
// archetype. Unknown occupied slots use generic silhouettes.
inline HandVisual hand_visual(const fl::ecs::components::Equipment* item,bool offhand) {
  if(!item) return HandVisual::Empty;
  const auto name=item->name();
  const auto contains=[&](std::string_view lower,std::string_view upper) {
    return name.find(lower)!=std::string_view::npos || name.find(upper)!=std::string_view::npos;
  };
  if(contains("shield","Shield") || contains("buckler","Buckler")) return HandVisual::Shield;
  if(contains("axe","Axe")) return HandVisual::Axe;
  if(contains("staff","Staff") || contains("wand","Wand")) return HandVisual::Staff;
  if(contains("bow","Bow")) return HandVisual::Bow;
  if(contains("sword","Sword") || contains("blade","Blade") || contains("dagger","Dagger")) return HandVisual::Blade;
  if(contains("tome","Tome") || contains("orb","Orb") || contains("focus","Focus")) return HandVisual::Focus;
  return offhand ? HandVisual::Focus : HandVisual::Blade;
}
inline EquipmentAppearance equipment_appearance(const entt::registry& registry,entt::entity entity) {
  const auto* member=registry.try_get<fl::ecs::components::PartyMember>(entity);
  if(!member) return {};
  using Slot=fl::loot::EquipmentSlot;
  const auto item=[&](Slot slot) -> const fl::ecs::components::Equipment* {
    const auto id=member->closet().equipped_item(slot);
    return registry.valid(id) ? registry.try_get<fl::ecs::components::Equipment>(id) : nullptr;
  };
  EquipmentAppearance result{armor_visual(item(Slot::helm)),armor_visual(item(Slot::chest)),
    armor_visual(item(Slot::boots)),armor_visual(item(Slot::sleeves)),
    hand_visual(item(Slot::mainhand),false),hand_visual(item(Slot::offhand),true),
    item(Slot::cape)!=nullptr,{},{}};
  for(std::size_t i=0;i<fl::loot::kEquipmentSlots.size();++i) {
    if(const auto* gear=item(fl::loot::kEquipmentSlots[i])) {
      result.colors[i]=fl::presentation::color_at(gear->palette_index());
      result.tiers[i]=gear->tier();
    }
  }
  return result;
}
struct ModelAssignment {
  entt::entity entity{entt::null};
  bool hostile{};
  bool alive{};
  bool frozen{};
  std::optional<fl::monster::MonsterKind> monster;
  EquipmentAppearance appearance;
};
struct BattlefieldOccupant {
  entt::entity entity{entt::null};
  bool alive{};
  EquipmentAppearance appearance{};
  std::optional<fl::monster::MonsterKind> monster{};
  BattlefieldVisual visual{};
  fl::presentation::CombatPose pose{};
  float sweep{};
  bool operator==(const BattlefieldOccupant&) const = default;
};
struct BattlefieldLoot {
  std::string name;
  fl::loot::Tier tier{};
  bool unique{};
  float progress{};
  bool operator==(const BattlefieldLoot&) const = default;
};
struct BattlefieldRoster {
  std::array<BattlefieldOccupant,battlefield_capacity> heroes{}, enemies{};
  std::uint64_t beat{};
  std::vector<BattlefieldLoot> loot;
  std::string_view arena_id{fl::primitives::arena_ids[0][0]};
  bool operator==(const BattlefieldRoster&) const = default;
};
template<class Models>
BattlefieldRoster battlefield_roster(const fl::context::AccountReadCtx& account, std::size_t selected,
                                     const Models& models, std::uint64_t beat) {
  BattlefieldRoster result;
  result.beat = beat;
  const auto& parties = account.account_data().parties();
  if (selected >= parties.size()) return result;
  const auto& party = parties[selected];
  const auto now = fl::ecs::components::decal_time(account.reg());
  if (const auto* recent = account.reg().try_get<fl::ecs::components::LootCelebrations>(party.party_id())) {
    for (const auto& entry : recent->entries) {
      const float progress = entry.progress(now);
      if (progress < 1.0F) result.loot.push_back({entry.name, entry.tier, entry.unique, progress});
    }
  }
  result.arena_id = models.arena();
  for (bool hostile : {false, true}) {
    auto& side = hostile ? result.enemies : result.heroes;
    std::size_t index = 0;
    for (auto entity : models.visible(hostile))
      side[index++] = models.occupant(entity, battlefield_visual(account.reg(), entity, now));
  }
  return result;
}
} // namespace fl::mobile
