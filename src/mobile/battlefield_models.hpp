#pragma once
#include <entt/entity/registry.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#include "battlefield_content.hpp"
#include "battlefield_roster.hpp"

namespace fl::mobile {
// Presentation-only entities. Asset definitions are immutable and shared;
// neither these entities nor their lifecycle belong to the simulation registry.
struct ModelOwner { entt::entity root; };
struct ModelSource { entt::entity combatant; bool hostile; };
struct ModelPart { battlefield_content::Part definition; bool detail; };

template<class Emit>
void select_model_parts(const BattlefieldOccupant& member,bool hostile,Emit&& emit) {
  const auto& appearance=member.appearance;
  const auto style=static_cast<std::uint32_t>(member.entity)%5U;
  if(hostile) {
    const auto parts=member.monster ? battlefield_content::monster_parts(*member.monster) :
      std::span<const battlefield_content::Part>{battlefield_content::scarecrow};
    for(const auto& part:parts) emit(part, false);
    return;
  }
  const auto variant=[&](std::string_view id) {
    for(const auto& part:battlefield_content::gear_variants)
      if(part.id==id) { emit(part, false); return; }
  };
  const auto detail=[&](std::string_view id) {
    for(const auto& part:battlefield_content::hero_details)
      if(part.id==id) {
        emit(part, true);
        return;
      }
  };
  for(auto part:battlefield_content::chibi) {
    if(!hostile) {
      if(part.id=="helmet" && appearance.head!=ArmorVisual::Plate) continue;
      if(part.id=="torso" && (appearance.chest==ArmorVisual::Leather || appearance.chest==ArmorVisual::Plate)) continue;
      if(part.id.ends_with("_shoulder") && appearance.sleeves!=ArmorVisual::Plate && appearance.chest!=ArmorVisual::Plate) continue;
      if(part.id=="shield" && appearance.offhand!=HandVisual::Shield) continue;
      if((part.id=="sword" || part.id=="sword_guard") && appearance.mainhand!=HandVisual::Blade) continue;
      if(part.id.ends_with("_boot") && appearance.boots==ArmorVisual::Plate) {
        part.material=battlefield_content::Material::Metal; part.tint={0.72F,0.78F,0.89F};
      }
    }
    emit(part, false);
  }
  if(!hostile) {
    using Slot=fl::loot::EquipmentSlot;
    if(appearance.head==ArmorVisual::Bare) {
      if(style==0U || style==3U) detail("hair_short");
      if(style==1U) detail("hair_long");
      if(style==2U) detail("hair_crest");
      if(style==3U || style==4U) detail("beard");
    }
    if(appearance.chest==ArmorVisual::Cloth) { detail("robe_skirt"); detail("robe_sash"); }
    if(appearance.chest==ArmorVisual::Leather) { detail("leather_belt"); detail("leather_buckle"); }
    if(appearance.chest==ArmorVisual::Plate && appearance.tier(Slot::chest)>=fl::loot::Tier::fine)
      detail("plate_crest");
    if(appearance.mainhand==HandVisual::Staff && appearance.tier(Slot::mainhand)>=fl::loot::Tier::sturdy)
      detail("staff_gem");
    if(appearance.mainhand==HandVisual::Blade && appearance.tier(Slot::mainhand)>=fl::loot::Tier::fine)
      detail("blade_gem");
    if(appearance.head==ArmorVisual::Cloth) variant("cloth_helm");
    if(appearance.head==ArmorVisual::Leather) variant("leather_helm");
    if(appearance.chest==ArmorVisual::Plate) variant("plate_chest");
    if(appearance.chest==ArmorVisual::Leather) variant("leather_chest");
    if(appearance.mainhand==HandVisual::Axe) { variant("staff"); variant("axe"); }
    if(appearance.mainhand==HandVisual::Staff) variant("staff");
    if(appearance.mainhand==HandVisual::Bow) variant("bow");
    if(appearance.offhand!=HandVisual::Empty && appearance.offhand!=HandVisual::Shield) variant("focus");
    if(appearance.cape) variant("cape");
  }
}

// Stable part identities across frames and equipment changes. The ordered
// handles preserve prefab submission order independently of EnTT storage order.
class BattlefieldModels {
  struct Actor {
    entt::entity root{entt::null};
    std::vector<entt::entity> parts;
  };
  entt::registry registry_;
  std::array<Actor,battlefield_capacity*2> actors_{};

  void clear(Actor& actor) {
    for(auto id:actor.parts) registry_.destroy(id);
    actor.parts.clear();
    if(actor.root!=entt::null) registry_.destroy(actor.root);
    actor.root=entt::null;
  }

public:
  void reset() { for(auto& actor:actors_) clear(actor); }

  void sync(std::size_t slot,bool hostile,const BattlefieldOccupant& member) {
    auto& actor=actors_.at(slot+(hostile ? battlefield_capacity : 0));
    if(member.entity==entt::null) { clear(actor); return; }
    if(actor.root!=entt::null &&
       registry_.get<ModelSource>(actor.root).combatant!=member.entity) clear(actor);
    if(actor.root==entt::null) {
      actor.root=registry_.create();
      registry_.emplace<ModelSource>(actor.root,member.entity,hostile);
    }
    std::vector<entt::entity> next;
    select_model_parts(member,hostile,[&](battlefield_content::Part part,bool detail) {
      const auto found=std::find_if(actor.parts.begin(),actor.parts.end(),[&](auto id) {
        return registry_.get<ModelPart>(id).definition.id==part.id;
      });
      if(found==actor.parts.end()) {
        const auto id=registry_.create();
        registry_.emplace<ModelOwner>(id,actor.root);
        registry_.emplace<ModelPart>(id,part,detail);
        next.push_back(id);
      } else {
        registry_.replace<ModelPart>(*found,part,detail);
        next.push_back(*found);
      }
    });
    for(auto id:actor.parts)
      if(std::find(next.begin(),next.end(),id)==next.end()) registry_.destroy(id);
    actor.parts=std::move(next);
  }

  [[nodiscard]] const entt::registry& registry() const { return registry_; }
  [[nodiscard]] std::span<const entt::entity> parts(std::size_t slot,bool hostile) const {
    return actors_.at(slot+(hostile ? battlefield_capacity : 0)).parts;
  }
};
} // namespace fl::mobile
