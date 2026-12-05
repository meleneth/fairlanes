#pragma once
#include <entt/entity/registry.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#include <utility>
#include <cmath>
#include "battlefield_content.hpp"
#include "battlefield_roster.hpp"

namespace fl::mobile {
// Presentation-only entities. Asset definitions are immutable and shared;
// neither these entities nor their lifecycle belong to the simulation registry.
struct ModelOwner { entt::entity root; };
struct ModelSource { entt::entity combatant; bool hostile; };
using ModelVector = std::array<float,3>;
struct ModelPart { std::string_view id; };
struct ModelLocalTransform { ModelVector position, scale; };
struct ModelMesh {
  battlefield_content::Shape shape;
  std::span<const battlefield_content::MeshVertex> vertices;
};
struct ModelMaterial {
  battlefield_content::Material kind;
  ModelVector tint;
  float repeat;
  std::string_view texture;
  bool detail;
};
struct ModelWorldTransform { ModelVector position, scale; float facing; };
struct ModelWorldTint { ModelVector value; };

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

  void update_equipment(entt::entity combatant,const EquipmentAppearance& appearance) {
    for(std::size_t slot=0;slot<battlefield_capacity;++slot) {
      const auto root=actors_[slot].root;
      if(root==entt::null || registry_.get<ModelSource>(root).combatant!=combatant) continue;
      BattlefieldOccupant member{};
      member.entity=combatant;
      member.appearance=appearance;
      sync(slot,false,member);
      return;
    }
  }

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
        return registry_.get<ModelPart>(id).id==part.id;
      });
      if(found==actor.parts.end()) {
        const auto id=registry_.create();
        registry_.emplace<ModelOwner>(id,actor.root);
        registry_.emplace<ModelPart>(id,part.id);
        next.push_back(id);
      } else {
        next.push_back(*found);
      }
      const auto id=next.back();
      registry_.emplace_or_replace<ModelLocalTransform>(id,part.at,part.size);
      registry_.emplace_or_replace<ModelMesh>(id,part.shape,part.mesh);
      registry_.emplace_or_replace<ModelMaterial>(id,part.material,part.tint,part.repeat,part.texture,detail);
    });
    for(auto id:actor.parts)
      if(std::find(next.begin(),next.end(),id)==next.end()) registry_.destroy(id);
    actor.parts=std::move(next);
  }

  void resolve(std::size_t slotIndex,bool hostile,const BattlefieldOccupant& member,
               ModelVector anchor,float phase,float idle,float recoil,bool portrait) {
    const auto& actor=actors_.at(slotIndex+(hostile ? battlefield_capacity : 0));
    const auto& appearance=member.appearance;
    const auto& visual=member.visual;
    const auto& pose=member.pose;
        const auto identity=static_cast<std::uint32_t>(member.entity);
        const auto style=identity%5U;
        constexpr std::array<ModelVector,5> skin_tones{{{1.0F,0.86F,0.72F},{0.81F,0.58F,0.40F},
          {0.58F,0.35F,0.23F},{0.95F,0.75F,0.58F},{0.72F,0.48F,0.34F}}};
        for(auto id:actor.parts) {
          auto part=definition(id);
          if(!hostile) {
            const float stature=0.94F+0.03F*static_cast<float>(style);
            const float breadth=0.94F+0.035F*static_cast<float>((identity/5U)%5U);
            part.at[0]*=breadth; part.size[0]*=breadth;
            part.at[1]*=stature; part.size[1]*=stature;
            if(part.id=="head" || part.id.ends_with("_arm")) part.tint=skin_tones[style];
          }
          if(hostile && !visual.frozen && member.alive) {
            if(part.id.find("satellite_")!=std::string_view::npos) {
              const float x=part.at[0], z=part.at[2];
              part.at[0]=x*std::cos(phase)-z*std::sin(phase);
              part.at[2]=x*std::sin(phase)+z*std::cos(phase);
            }
            if(part.id.find("tentacle_")!=std::string_view::npos ||
               part.id.find("segment_")!=std::string_view::npos)
              part.at[1]+=0.055F*std::sin(phase*2+part.at[0]*4+part.at[2]*3);
            if(part.id.find("leg_")!=std::string_view::npos || part.id.find("paw_")!=std::string_view::npos)
              part.at[2]+=0.035F*std::sin(phase*3+part.at[0]*4+part.at[2]*5);
          }
          const float facing=hostile && !portrait ? -1.0F : 1.0F;
          part.at[0]=anchor[0]+part.at[0]*facing;
          part.at[1]+=anchor[1];
          part.at[2]=anchor[2]+part.at[2]*facing;
          part.at[1]+=idle+pose.lift;
          part.at[2]+=(pose.forward-recoil)*facing;
          if(!visual.frozen && part.id.find("wing")!=std::string_view::npos)
            part.at[1]+=0.12F*std::sin(phase*3.0F);
          if(part.id.find("arm")!=std::string_view::npos || part.id=="sword" ||
              part.id=="sword_guard" || part.id=="staff" || part.id=="axe" || part.id=="bow") {
            part.at[1]+=0.20F*std::abs(pose.swing);
            part.at[2]+=0.22F*pose.swing*facing;
          }
          if(!hostile) {
            using Slot=fl::loot::EquipmentSlot;
            std::optional<Slot> gear_slot;
            if(part.id=="helmet" || part.id=="cloth_helm" || part.id=="leather_helm")
              gear_slot=Slot::helm;
            else if(part.id=="torso" || part.id=="plate_chest" || part.id=="leather_chest" || part.id=="robe_skirt")
              gear_slot=Slot::chest;
            else if(part.id.ends_with("_boot")) gear_slot=Slot::boots;
            else if(part.id.ends_with("_shoulder"))
              gear_slot=appearance.sleeves==ArmorVisual::Plate ? Slot::sleeves : Slot::chest;
            else if(part.id=="shield" || part.id=="focus") gear_slot=Slot::offhand;
            else if(part.id=="sword" || part.id=="sword_guard" || part.id=="axe" ||
                    part.id=="staff" || part.id=="bow") gear_slot=Slot::mainhand;
            else if(part.id=="cape") gear_slot=Slot::cape;
            if(gear_slot) {
              if(const auto rgb=appearance.color(*gear_slot))
                part.tint={rgb->red/255.0F,rgb->green/255.0F,rgb->blue/255.0F};
            }
          }
          if(visual.frozen) {
            constexpr ModelVector frost{0.38F,0.78F,1.0F};
            for(std::size_t i=0;i<3;++i) part.tint[i]=0.38F*part.tint[i]+0.62F*frost[i];
          }
          if(visual.tint) {
            const auto tint=*visual.tint;
            const ModelVector color{tint.red/255.0F,tint.green/255.0F,tint.blue/255.0F};
            const float strength=visual.hit ? 0.75F : 0.30F;
            for(std::size_t i=0;i<3;++i) part.tint[i]=part.tint[i]*(1-strength)+color[i]*strength;
          }

          registry_.emplace_or_replace<ModelWorldTransform>(id,part.at,part.size,facing);
          registry_.emplace_or_replace<ModelWorldTint>(id,part.tint);
        }
  }

  [[nodiscard]] battlefield_content::Part definition(entt::entity id) const {
    const auto& name=registry_.get<ModelPart>(id);
    const auto& local=registry_.get<ModelLocalTransform>(id);
    const auto& mesh=registry_.get<ModelMesh>(id);
    const auto& material=registry_.get<ModelMaterial>(id);
    return {name.id,mesh.shape,local.position,local.scale,material.kind,
      material.tint,material.repeat,mesh.vertices,material.texture};
  }
  [[nodiscard]] battlefield_content::Part resolved(entt::entity id) const {
    auto part=definition(id);
    const auto& world=registry_.get<ModelWorldTransform>(id);
    part.at=world.position;
    part.size=world.scale;
    part.tint=registry_.get<ModelWorldTint>(id).value;
    return part;
  }

  [[nodiscard]] const entt::registry& registry() const { return registry_; }
  [[nodiscard]] std::span<const entt::entity> parts(std::size_t slot,bool hostile) const {
    return actors_.at(slot+(hostile ? battlefield_capacity : 0)).parts;
  }
};
} // namespace fl::mobile
