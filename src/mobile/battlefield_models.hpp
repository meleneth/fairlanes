#pragma once

#include "battlefield_content.hpp"
#include "battlefield_rigs.hpp"
#include "battlefield_roster.hpp"
#include "fl/presentation/animation/playback.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fl::mobile {
namespace skeletal = fl::presentation::animation;
using ModelVector = skeletal::Vector;

// The scene registry owns both actor roots and independently managed mesh
// attachments. Only their source identifiers refer to the simulation world.
struct ModelOwner { entt::entity root; };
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
struct ActorParts { std::vector<entt::entity> ordered; };

enum class PartGroup { Core, Head, Chest, Shoulders, Boots, Mainhand, Offhand, Cape };

inline PartGroup part_group(std::string_view id) {
  if (id == "helmet" || id == "cloth_helm" || id == "leather_helm" ||
      id.starts_with("hair_") || id == "beard") return PartGroup::Head;
  if (id == "torso" || id == "plate_chest" || id == "leather_chest" || id.starts_with("robe_") ||
      id == "leather_belt" || id == "leather_buckle" || id == "plate_crest") return PartGroup::Chest;
  if (id.ends_with("_shoulder")) return PartGroup::Shoulders;
  if (id.ends_with("_boot")) return PartGroup::Boots;
  if (id == "shield" || id == "focus") return PartGroup::Offhand;
  if (id == "sword" || id == "sword_guard" || id == "axe" || id == "staff" ||
      id == "bow" || id.ends_with("_gem")) return PartGroup::Mainhand;
  if (id == "cape") return PartGroup::Cape;
  return PartGroup::Core;
}

inline bool affected_by(PartGroup group, fl::loot::EquipmentSlot slot) {
  using Slot = fl::loot::EquipmentSlot;
  switch (slot) {
    case Slot::helm: return group == PartGroup::Head;
    case Slot::chest: return group == PartGroup::Chest || group == PartGroup::Shoulders;
    case Slot::sleeves: return group == PartGroup::Shoulders;
    case Slot::boots: return group == PartGroup::Boots;
    case Slot::mainhand: return group == PartGroup::Mainhand;
    case Slot::offhand: return group == PartGroup::Offhand;
    case Slot::cape: return group == PartGroup::Cape;
    default: return false;
  }
}

inline std::optional<fl::loot::EquipmentSlot> tint_slot(std::string_view id,
                                                       const EquipmentAppearance& appearance) {
  using Slot = fl::loot::EquipmentSlot;
  switch (part_group(id)) {
    case PartGroup::Head:
      if (!id.starts_with("hair_") && id != "beard") return Slot::helm;
      break;
    case PartGroup::Chest:
      if (id == "torso" || id.ends_with("_chest") || id == "robe_skirt") return Slot::chest;
      break;
    case PartGroup::Shoulders: return appearance.sleeves == ArmorVisual::Plate ? Slot::sleeves : Slot::chest;
    case PartGroup::Boots: return Slot::boots;
    case PartGroup::Mainhand:
      if (!id.ends_with("_gem")) return Slot::mainhand;
      break;
    case PartGroup::Offhand: return Slot::offhand;
    case PartGroup::Cape: return Slot::cape;
    case PartGroup::Core: break;
  }
  return std::nullopt;
}

template<class Emit>
void select_model_parts(const ModelAssignment& member,Emit&& emit) {
  const auto& appearance=member.appearance;
  const auto style=static_cast<std::uint32_t>(member.entity)%5U;
  if(member.hostile) {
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
      if(part.id=="helmet" && appearance.head!=ArmorVisual::Plate) continue;
      if(part.id=="torso" && (appearance.chest==ArmorVisual::Leather || appearance.chest==ArmorVisual::Plate)) continue;
      if(part.id.ends_with("_shoulder") && appearance.sleeves!=ArmorVisual::Plate && appearance.chest!=ArmorVisual::Plate) continue;
      if(part.id=="shield" && appearance.offhand!=HandVisual::Shield) continue;
      if((part.id=="sword" || part.id=="sword_guard") && appearance.mainhand!=HandVisual::Blade) continue;
      if(part.id.ends_with("_boot") && appearance.boots==ArmorVisual::Plate) {
        part.material=battlefield_content::Material::Metal; part.tint={0.72F,0.78F,0.89F};
      }
    emit(part, false);
  }
  {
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

struct VisualActorRemoved { entt::entity actor; };
using BattlefieldModelBus = seerin::VariantBus<std::variant<VisualActorRemoved>>;

class BattlefieldModels {
  BattlefieldModelBus events_;
  skeletal::RigLibrary assets_{battlefield_rigs};
  entt::registry registry_;
  skeletal::AnimationSystem animation_{registry_};
  fl::presentation::CombatAnimationTimeline legacy_;
  std::unordered_map<entt::entity, entt::entity> roots_;
  std::array<std::vector<entt::entity>, 2> sides_;
  fl::presentation::PresentationStamp sampled_{};
  std::uint64_t revision_{}, evaluated_revision_{}, pose_revision_{};

  [[nodiscard]] entt::entity root(entt::entity actor) const {
    const auto entry = roots_.find(actor);
    return entry != roots_.end() ? entry->second : entt::null;
  }

  void clear_parts(entt::entity owner) {
    auto& attachments = registry_.get<ActorParts>(owner).ordered;
    for (auto part : attachments) registry_.destroy(part);
    attachments.clear();
  }

  entt::entity create_part(entt::entity owner, const battlefield_content::Part& part, bool detail) {
    const auto id = registry_.create();
    registry_.emplace<ModelOwner>(id, owner);
    registry_.emplace<ModelPart>(id, part.id);
    registry_.emplace<ModelLocalTransform>(id, part.at, part.size);
    registry_.emplace<ModelMesh>(id, part.shape, part.mesh);
    registry_.emplace<ModelMaterial>(id, part.material, part.tint, part.repeat, part.texture, detail);
    if (!part.attachment.empty())
      registry_.emplace<skeletal::BoneAttachment>(
          id, animation_.bind(owner, part.attachment, part.offset, part.socket_space));
    return id;
  }

  void replace_equipment_parts(entt::entity owner, const ModelAssignment& model,
                               fl::loot::EquipmentSlot slot) {
    auto& attachments = registry_.get<ActorParts>(owner).ordered;
    std::vector<entt::entity> next;
    next.reserve(attachments.size());
    select_model_parts(model, [&](const auto& part, bool detail) {
      const auto found = std::find_if(attachments.begin(), attachments.end(), [&](auto id) {
        return registry_.get<ModelPart>(id).id == part.id;
      });
      if (found != attachments.end()) {
        // Retain an existing attachment unless its mesh or material changed.
        const auto& material = registry_.get<ModelMaterial>(*found);
        if (!affected_by(part_group(part.id), slot) ||
            (material.kind == part.material && material.tint == part.tint)) {
          next.push_back(*found);
          return;
        }
      }
      if (affected_by(part_group(part.id), slot)) next.push_back(create_part(owner, part, detail));
    });
    for (auto part : attachments)
      if (affected_by(part_group(registry_.get<ModelPart>(part).id), slot) &&
          std::find(next.begin(), next.end(), part) == next.end())
        registry_.destroy(part);
    attachments = std::move(next);
  }

  static ModelVector proportions(entt::entity actor, bool hostile) {
    if (hostile) return {1, 1, 1};
    const auto id = static_cast<std::uint32_t>(actor);
    return {0.94F + 0.035F * static_cast<float>((id / 5U) % 5U),
            0.94F + 0.03F * static_cast<float>(id % 5U), 1.f};
  }

  static ModelVector tint(ModelVector color, std::string_view id, const BattlefieldOccupant& member, bool hostile) {
    if (!hostile) {
      constexpr std::array<ModelVector, 5> skin_tones{{{1, 0.86F, 0.72F}, {0.81F, 0.58F, 0.40F},
          {0.58F, 0.35F, 0.23F}, {0.95F, 0.75F, 0.58F}, {0.72F, 0.48F, 0.34F}}};
      if (id == "head" || id.ends_with("_arm")) color = skin_tones[static_cast<std::uint32_t>(member.entity) % 5U];
      if (const auto slot = tint_slot(id, member.appearance))
        if (const auto rgb = member.appearance.color(*slot))
          color = {rgb->red / 255.0F, rgb->green / 255.0F, rgb->blue / 255.0F};
    }
    const auto& visual = member.visual;
    if (visual.frozen) {
      constexpr ModelVector frost{0.38F, 0.78F, 1.f};
      for (std::size_t i = 0; i < 3; ++i) color[i] = 0.38F * color[i] + 0.62F * frost[i];
    }
    if (visual.tint) {
      const auto rgb = *visual.tint;
      const ModelVector glow{rgb.red / 255.0F, rgb.green / 255.0F, rgb.blue / 255.0F};
      const float weight = visual.hit ? 0.75F : 0.30F;
      for (std::size_t i = 0; i < 3; ++i) color[i] = color[i] * (1 - weight) + glow[i] * weight;
    }
    return color;
  }

public:
  void reset() {
    registry_.clear();
    roots_.clear();
    for (auto& side : sides_) side.clear();
    legacy_.reset();
    arena_ = fl::primitives::arena_ids[0][0];
    sampled_ = {};
    ++revision_;
  }

  void remove(entt::entity entity) {
    const auto owner = root(entity);
    if (owner == entt::null) return;
    std::erase(sides_[registry_.get<ModelAssignment>(owner).hostile], entity);
    legacy_.remove(entity);
    clear_parts(owner);
    registry_.destroy(owner);
    roots_.erase(entity);
    ++revision_;
    events_.emit(VisualActorRemoved{entity});
  }

  void assign(const ModelAssignment& model, fl::presentation::PresentationStamp when) {
    auto owner = root(model.entity);
    if (owner != entt::null && registry_.get<ModelAssignment>(owner).hostile != model.hostile) {
      remove(model.entity);
      owner = entt::null;
    }
    auto& side = sides_[model.hostile];
    if (owner == entt::null) {
      if (side.size() >= battlefield_capacity) return;
      owner = registry_.create();
      roots_.emplace(model.entity, owner);
      registry_.emplace<ActorParts>(owner);
      registry_.emplace<ModelAssignment>(owner, model);
      side.push_back(model.entity);
    } else {
      const auto& existing = registry_.get<ModelAssignment>(owner);
      if (existing.monster == model.monster) return;
      clear_parts(owner);
      legacy_.remove(model.entity);
      registry_.get<ModelAssignment>(owner) = model;
    }
    const auto rig = model.hostile
        ? (model.monster ? battlefield_content::monster_rig(*model.monster) : std::string_view{})
        : battlefield_content::chibi_rig;
    if (rig.empty()) {
      animation_.release(owner);
      legacy_.add(model.entity, model.alive, when.beat);
    } else {
      animation_.assign(owner, assets_.at(rig), when.seconds, model.alive);
      animation_.freeze(owner, model.frozen, when.seconds);
    }
    auto& attachments = registry_.get<ActorParts>(owner).ordered;
    select_model_parts(model, [&](const auto& part, bool detail) {
      attachments.push_back(create_part(owner, part, detail));
    });
    ++revision_;
  }

  void begin_encounter(std::string_view arena) {
    arena_ = arena.empty() ? fl::primitives::arena_ids[0][0] : arena;
    ++revision_;
  }

  void end_encounter(fl::presentation::PresentationStamp when) {
    while (!sides_[true].empty()) remove(sides_[true].back());
    for (const auto entity : sides_[false]) animation_.end_encounter(root(entity), when.seconds);
    begin_encounter(fl::primitives::arena_ids[0][0]);
  }

  void update_equipment(entt::entity entity, fl::loot::EquipmentSlot slot,
                        const EquipmentAppearance& appearance) {
    const auto owner = root(entity);
    if (owner == entt::null) return;
    auto& model = registry_.get<ModelAssignment>(owner);
    if (model.hostile) return;
    model.appearance.replace(slot, appearance);
    replace_equipment_parts(owner, model, slot);
    ++revision_;
  }

  void receive(const fl::presentation::StampedCombatVisualEvent& stamp) {
    using namespace fl::presentation;
    const auto entity = visual_actor(stamp.event);
    const auto owner = root(entity);
    if (owner == entt::null) return;
    auto& model = registry_.get<ModelAssignment>(owner);
    if (model.hostile && std::holds_alternative<fl::events::CombatantFled>(stamp.event)) {
      remove(entity);
      return;
    }
    if (std::holds_alternative<CombatantDied>(stamp.event)) model.alive = false;
    if (std::holds_alternative<CombatantRevived>(stamp.event)) model.alive = true;
    if (!registry_.all_of<skeletal::SkeletonRef>(owner)) {
      legacy_.consume(stamp);
    } else {
      const auto now = stamp.when.seconds;
      std::visit([&](const auto& event) {
        using Event = std::decay_t<decltype(event)>;
        if constexpr (std::is_same_v<Event, fl::events::SkillCastStarted>) {
          using A = fl::skills::SkillVisualArchetype;
          switch (fl::skills::visual_archetype_for(event.skill)) {
            case A::Impact: case A::Slash: case A::Sweep: case A::Bite:
              animation_.request(owner, skeletal::Attack{}, now);
              break;
            case A::Observe: break;
            default: animation_.request(owner, skeletal::Cast{}, now); break;
          }
        } else if constexpr (std::is_same_v<Event, CombatantDamaged>) {
          animation_.request(owner, skeletal::Hit{}, now);
        } else if constexpr (std::is_same_v<Event, CombatantDied>) {
          animation_.request(owner, skeletal::Die{}, now);
        } else if constexpr (std::is_same_v<Event, CombatantRevived>) {
          animation_.request(owner, skeletal::Revive{}, now);
        } else if constexpr (std::is_same_v<Event, fl::events::FreezeStarted>) {
          animation_.freeze(owner, true, now);
        } else if constexpr (std::is_same_v<Event, fl::events::FreezeEnded>) {
          animation_.freeze(owner, false, now);
        }
      }, stamp.event);
    }
    ++revision_;
  }

  void evaluate(fl::presentation::PresentationStamp frame) {
    if (sampled_.seconds == frame.seconds && sampled_.beat == frame.beat &&
        evaluated_revision_ == revision_) return;
    legacy_.advance_to(frame.beat);
    animation_.evaluate(frame.seconds);
    sampled_ = frame;
    evaluated_revision_ = revision_;
    ++pose_revision_;
  }

  template<class Listener> auto observe_removal(Listener&& listener) {
    return events_.subscribe<VisualActorRemoved>(std::forward<Listener>(listener));
  }

  [[nodiscard]] std::uint64_t pose_revision() const { return pose_revision_; }
  [[nodiscard]] fl::presentation::PresentationStamp sampled_at() const { return sampled_; }
  [[nodiscard]] std::string_view arena() const { return arena_; }
  [[nodiscard]] std::span<const entt::entity> visible(bool hostile) const { return sides_[hostile]; }
  [[nodiscard]] bool contains(entt::entity actor) const { return root(actor) != entt::null; }

  [[nodiscard]] BattlefieldOccupant occupant(entt::entity actor, BattlefieldVisual visual = {}) const {
    const auto owner = root(actor);
    if (owner == entt::null) return {};
    const auto& model = registry_.get<ModelAssignment>(owner);
    const auto pose = legacy_.sample(actor);
    const auto* playback = registry_.try_get<skeletal::AnimationPlayback>(owner);
    float sweep = pose.swing;
    if (playback && !playback->frozen && playback->role() == skeletal::Role::Attack) {
      const auto phase = playback->base.phase(sampled_.seconds);
      sweep = std::max(0.f, 1.f - std::abs(phase - 0.55F) * 6.f);
    }
    return {actor, model.alive, model.appearance, model.monster, std::move(visual), pose, sweep};
  }

  [[nodiscard]] std::span<const entt::entity> parts(entt::entity actor) const {
    const auto owner = root(actor);
    if (owner == entt::null) return {};
    return registry_.get<ActorParts>(owner).ordered;
  }

  struct Submission {
    battlefield_content::Part part;
    std::optional<skeletal::RigidTransform> rigid;
    float facing;
    bool detail;
  };

  [[nodiscard]] Submission project(entt::entity id, const BattlefieldOccupant& member, bool hostile,
                                   ModelVector anchor, float phase, bool portrait) const {
    const auto& name = registry_.get<ModelPart>(id);
    const auto& local = registry_.get<ModelLocalTransform>(id);
    const auto& mesh = registry_.get<ModelMesh>(id);
    const auto& material = registry_.get<ModelMaterial>(id);
    battlefield_content::Part part{name.id, mesh.shape, local.position, local.scale, material.kind,
      tint(material.tint, name.id, member, hostile), material.repeat, mesh.vertices, material.texture};
    const float facing = hostile && !portrait ? -1.f : 1.f;
    if (const auto* binding = registry_.try_get<skeletal::BoneAttachment>(id)) {
      const auto world = skeletal::actor_world(anchor, proportions(member.entity, hostile), facing);
      const auto matrix = world * animation_.attachment_matrix(*binding, skeletal::trs(part.at, part.size));
      part.at = {};
      part.size = {1, 1, 1};
      return {part, skeletal::RigidTransform{matrix}, 1.f, material.detail};
    }
    const auto& visual = member.visual;
    const auto& pose = member.pose;
    if (!visual.frozen && member.alive) {
      if (part.id.find("satellite_") != std::string_view::npos) {
        const float x = part.at[0], z = part.at[2];
        part.at[0] = x * std::cos(phase) - z * std::sin(phase);
        part.at[2] = x * std::sin(phase) + z * std::cos(phase);
      }
      if (part.id.find("tentacle_") != std::string_view::npos || part.id.find("segment_") != std::string_view::npos)
        part.at[1] += 0.055F * std::sin(phase * 2 + part.at[0] * 4 + part.at[2] * 3);
      if (part.id.find("leg_") != std::string_view::npos || part.id.find("paw_") != std::string_view::npos)
        part.at[2] += 0.035F * std::sin(phase * 3 + part.at[0] * 4 + part.at[2] * 5);
    }
    const float idle = visual.frozen ? 0.f : 0.01F * (1.f + std::sin(phase));
    const float recoil = visual.hit ? 0.24F : 0.f;
    part.at[0] = anchor[0] + part.at[0] * facing;
    part.at[1] += anchor[1] + idle + pose.lift;
    part.at[2] = anchor[2] + (part.at[2] + pose.forward - recoil) * facing;
    if (!visual.frozen && part.id.find("wing") != std::string_view::npos)
      part.at[1] += 0.12F * std::sin(phase * 3.f);
    if (part.id.find("arm") != std::string_view::npos) {
      part.at[1] += 0.20F * std::abs(pose.swing);
      part.at[2] += 0.22F * pose.swing * facing;
    }
    return {part, std::nullopt, facing, material.detail};
  }

  [[nodiscard]] const entt::registry& registry() const { return registry_; }
  [[nodiscard]] entt::entity presentation_root(entt::entity actor) const { return root(actor); }

  [[nodiscard]] const skeletal::AnimationPlayback* playback(entt::entity actor) const {
    return registry_.try_get<skeletal::AnimationPlayback>(root(actor));
  }

  [[nodiscard]] double pose_sample_time(entt::entity actor) const {
    return registry_.get<skeletal::SkeletonPose>(root(actor)).sampled_at;
  }

  template<class Joint, class Socket>
  void debug_rig(entt::entity actor, bool hostile, ModelVector anchor, Joint joint, Socket socket) const {
    const auto owner = root(actor);
    const auto* ref = registry_.try_get<skeletal::SkeletonRef>(owner);
    if (!ref) return;
    const auto& pose = registry_.get<skeletal::SkeletonPose>(owner);
    const auto world = skeletal::actor_world(anchor, proportions(actor, hostile), hostile ? -1.f : 1.f);
    const auto parents = ref->rig->skeleton.joint_parents();
    for (std::size_t i = 0; i < pose.model_joints.size(); ++i) {
      const auto at = skeletal::point(world * pose.model_joints[i], {});
      const auto parent = parents[i];
      joint(at, parent < 0 ? at : skeletal::point(world * pose.model_joints[static_cast<std::size_t>(parent)], {}));
    }
    for (const auto& [name, binding] : ref->rig->sockets)
      socket(skeletal::point(world * pose.model_joints[binding.joint] * binding.local, {}), name);
  }

private:
  std::string_view arena_{fl::primitives::arena_ids[0][0]};
};
}
