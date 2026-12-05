#pragma once

#include "battlefield_actions.hpp"
#include "battlefield_content.hpp"
#include "battlefield_rigs.hpp"
#include "battlefield_roster.hpp"
#include "inspection_details.hpp"
#include "fl/presentation/animation/playback.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <stdexcept>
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
// InspectionDetails on a root is the second ownership marker.
struct BattlefieldPresence {};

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
  // Only sources that still exist can route events to a presentation root.
  std::unordered_map<entt::entity, entt::entity> roots_;
  entt::entity inspected_{entt::null};
  std::array<std::vector<entt::entity>, 2> sides_;
  fl::presentation::PresentationStamp sampled_{};
  std::uint64_t revision_{}, evaluated_revision_{}, pose_revision_{};

  [[nodiscard]] entt::entity root(entt::entity actor) const {
    const auto entry = roots_.find(actor);
    return entry != roots_.end() ? entry->second : entt::null;
  }

  void release_if_unowned(entt::entity owner) {
    if (registry_.any_of<BattlefieldPresence, InspectionDetails>(owner)) return;
    const auto source = registry_.get<ModelAssignment>(owner).entity;
    if (root(source) == owner) roots_.erase(source);
    clear_parts(owner);
    registry_.destroy(owner);
    ++revision_;
  }

  static std::string_view hero_action(battlefield_content::ActionMotion motion, HandVisual weapon,
                                      fl::skills::SkillId skill) {
    using Cue = battlefield_content::MotionCue;
    using Skill = fl::skills::SkillId;
    if (weapon == HandVisual::Bow &&
        (skill == Skill::SnapShot || skill == Skill::BurstFire || skill == Skill::SuppressingFire))
      return "humanoid_bow";
    if (motion.cue != Cue::Attack) return motion.clip;
    switch (weapon) {
      case HandVisual::Blade: return motion.clip;
      case HandVisual::Axe: return "humanoid_axe";
      case HandVisual::Staff: return "humanoid_staff";
      case HandVisual::Bow:
      case HandVisual::Empty:
      case HandVisual::Shield:
      case HandVisual::Focus: return "humanoid_punch";
    }
    return motion.clip;
  }

  static const skeletal::Clip* variant(const skeletal::Rig& rig, std::string_view suffix) {
    const auto found = std::ranges::find_if(rig.clips, [suffix](const skeletal::Clip& clip) {
      return clip.id().ends_with(suffix);
    });
    return found != rig.clips.end() ? &*found : nullptr;
  }

  static skeletal::IdleVariation idle_variation(const skeletal::Rig& rig, entt::entity actor) {
    auto seed = static_cast<std::uint32_t>(entt::to_integral(actor));
    seed ^= seed >> 16;
    seed *= 0x7feb352dU;
    seed ^= seed >> 15;
    seed *= 0x846ca68bU;
    seed ^= seed >> 16;
    return {(seed & 1U) ? variant(rig, "_alert") : nullptr,
            static_cast<double>(seed >> 8) / 16777216.0};
  }

  void start_flight(entt::entity owner, skeletal::Time now) {
    const auto& rig = *registry_.get<skeletal::SkeletonRef>(owner).rig;
    if (const auto* flight = variant(rig, "_flight"))
      animation_.play_additive(owner, flight->id(), now);
  }

  void animate_skill(entt::entity owner, const ModelAssignment& model, fl::skills::SkillId skill,
                     skeletal::Time now) {
    using namespace battlefield_content;
    auto motion = model.monster && model.hostile ? monster_motion(*model.monster, skill) : hero_motion(skill);
    if (motion.clip.empty()) throw std::logic_error("missing battlefield skill motion");
    if (!model.hostile) motion.clip = hero_action(motion, model.appearance.mainhand, skill);
    else if (!model.monster)
      motion.clip = motion.cue == MotionCue::Attack ? "dummy_attack" : "dummy_cast";
    if (motion.cue == MotionCue::Attack) animation_.request(owner, skeletal::Attack{motion.clip}, now);
    else animation_.request(owner, skeletal::Cast{motion.clip}, now);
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
    inspected_ = entt::null;
    registry_.clear();
    roots_.clear();
    for (auto& side : sides_) side.clear();
    arena_ = fl::primitives::arena_ids[0][0];
    sampled_ = {};
    ++revision_;
  }

  void clear_battlefield() {
    for (auto& side : sides_)
      while (!side.empty()) remove(side.back());
    begin_encounter(fl::primitives::arena_ids[0][0]);
  }

  void remove(entt::entity entity) {
    const auto owner = root(entity);
    if (owner == entt::null || !registry_.remove<BattlefieldPresence>(owner)) return;
    std::erase(sides_[registry_.get<ModelAssignment>(owner).hostile], entity);
    release_if_unowned(owner);
    ++revision_;
    events_.emit(VisualActorRemoved{entity});
  }

  bool inspect(entt::entity entity, InspectionDetails details) {
    if (!contains(entity)) return false;
    const auto owner = root(entity);
    if (inspected_ != owner) {
      clear_inspection();
      inspected_ = owner;
    }
    registry_.emplace_or_replace<InspectionDetails>(owner, std::move(details));
    return true;
  }

  void clear_inspection() {
    const auto owner = std::exchange(inspected_, entt::null);
    if (owner == entt::null) return;
    registry_.remove<InspectionDetails>(owner);
    release_if_unowned(owner);
  }

  [[nodiscard]] bool inspects_source(entt::entity entity) const {
    return inspected_ != entt::null && root(entity) == inspected_;
  }

  [[nodiscard]] entt::entity manageable_inspection() const {
    if (inspected_ == entt::null || !registry_.all_of<BattlefieldPresence>(inspected_))
      return entt::null;
    const auto& model = registry_.get<ModelAssignment>(inspected_);
    return model.hostile || !inspects_source(model.entity) ? entt::null : model.entity;
  }

  [[nodiscard]] const InspectionDetails* inspection_details() const {
    return registry_.try_get<InspectionDetails>(inspected_);
  }

  void refresh_inspection(entt::entity entity, InspectionDetails details,
                          const EquipmentAppearance& appearance) {
    if (!inspects_source(entity)) return;
    registry_.replace<InspectionDetails>(inspected_, std::move(details));
    const auto& model = registry_.get<ModelAssignment>(inspected_);
    if (model.hostile || appearance == model.appearance) return;
    for (const auto slot : fl::loot::kEquipmentSlots) {
      const auto& current = registry_.get<ModelAssignment>(inspected_).appearance;
      auto next = current;
      next.replace(slot, appearance);
      if (next != current) update_equipment(entity, slot, appearance);
    }
  }

  void assign(const ModelAssignment& model, fl::presentation::PresentationStamp when) {
    auto owner = root(model.entity);
    if (owner != entt::null) {
      const auto& existing = registry_.get<ModelAssignment>(owner);
      if (existing.hostile != model.hostile || existing.monster != model.monster) {
        remove(model.entity);
        roots_.erase(model.entity);
        owner = entt::null;
      }
    }
    auto& side = sides_[model.hostile];
    if (owner != entt::null && registry_.all_of<BattlefieldPresence>(owner)) return;
    if (side.size() >= battlefield_capacity) return;
    side.push_back(model.entity);
    if (owner != entt::null) {
      registry_.emplace<BattlefieldPresence>(owner);
      ++revision_;
      return;
    }

    owner = registry_.create();
    roots_.emplace(model.entity, owner);
    registry_.emplace<BattlefieldPresence>(owner);
    registry_.emplace<ActorParts>(owner);
    registry_.emplace<ModelAssignment>(owner, model);
    const auto rig_name = model.hostile
        ? (model.monster ? battlefield_content::monster_rig(*model.monster) : battlefield_content::scarecrow_rig)
        : battlefield_content::chibi_rig;
    const auto& rig = assets_.at(rig_name);
    animation_.assign(owner, rig, when.seconds, model.alive, idle_variation(rig, model.entity));
    if (model.alive) start_flight(owner, when.seconds);
    animation_.freeze(owner, model.frozen, when.seconds);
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

  void celebrate(fl::presentation::PresentationStamp when) {
    for (const auto entity : sides_[false])
      animation_.request(root(entity), skeletal::Celebrate{"humanoid_victory"}, when.seconds);
    ++revision_;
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
    if (std::holds_alternative<CombatantRetiring>(stamp.event)) {
      remove(entity);
      roots_.erase(entity);
      return;
    }
    if (std::holds_alternative<CombatantDetailsChanged>(stamp.event)) return;
    auto& model = registry_.get<ModelAssignment>(owner);
    if (model.hostile && std::holds_alternative<fl::events::CombatantFled>(stamp.event)) {
      remove(entity);
      return;
    }
    if (std::holds_alternative<CombatantDied>(stamp.event)) model.alive = false;
    if (std::holds_alternative<CombatantRevived>(stamp.event)) model.alive = true;
    const auto now = stamp.when.seconds;
    std::visit([&](const auto& event) {
      using Event = std::decay_t<decltype(event)>;
      if constexpr (std::is_same_v<Event, fl::events::SkillCastStarted>) {
        animate_skill(owner, model, event.skill.base, now);
      } else if constexpr (std::is_same_v<Event, fl::events::SkillCastFinished>) {
        animation_.request(owner, skeletal::ActionEnded{}, now);
      } else if constexpr (std::is_same_v<Event, CombatantDamaged>) {
        animation_.request(owner, skeletal::Hit{}, now);
      } else if constexpr (std::is_same_v<Event, AttackMissed>) {
        const auto& rig = *registry_.get<skeletal::SkeletonRef>(owner).rig;
        const auto* evade = variant(rig, "_evade");
        if (!evade) throw std::logic_error("missing battlefield evasion clip");
        animation_.play_additive(owner, evade->id(), now);
      } else if constexpr (std::is_same_v<Event, CombatantDied>) {
        animation_.request(owner, skeletal::Die{}, now);
      } else if constexpr (std::is_same_v<Event, CombatantRevived>) {
        animation_.request(owner, skeletal::Revive{model.hostile ? "" : "humanoid_revive"}, now);
        start_flight(owner, now);
      } else if constexpr (std::is_same_v<Event, CombatantLevelledUp>) {
        if (!model.hostile) animation_.play_additive(owner, "humanoid_level_up", now);
      } else if constexpr (std::is_same_v<Event, fl::events::FreezeStarted>) {
        animation_.freeze(owner, true, now);
      } else if constexpr (std::is_same_v<Event, fl::events::FreezeEnded>) {
        animation_.freeze(owner, false, now);
      }
    }, stamp.event);
    ++revision_;
  }

  void evaluate(fl::presentation::PresentationStamp frame) {
    if (sampled_.seconds == frame.seconds && sampled_.beat == frame.beat &&
        evaluated_revision_ == revision_) return;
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
  [[nodiscard]] bool contains(entt::entity actor) const {
    const auto owner = root(actor);
    return owner != entt::null && registry_.all_of<BattlefieldPresence>(owner);
  }

  [[nodiscard]] BattlefieldOccupant occupant(entt::entity actor, BattlefieldVisual visual = {}) const {
    return occupant_for(root(actor), std::move(visual));
  }

  [[nodiscard]] BattlefieldOccupant inspection_occupant() const {
    return occupant_for(inspected_);
  }

  [[nodiscard]] std::span<const entt::entity> parts(entt::entity actor) const {
    return parts_for(root(actor));
  }

  [[nodiscard]] std::span<const entt::entity> parts_for(entt::entity owner) const {
    return owner == entt::null ? std::span<const entt::entity>{}
                               : std::span<const entt::entity>{registry_.get<ActorParts>(owner).ordered};
  }

  struct Submission {
    battlefield_content::Part part;
    skeletal::RigidTransform rigid;
    bool detail;
  };

  [[nodiscard]] Submission project(entt::entity id, const BattlefieldOccupant& member, bool hostile,
                                   ModelVector anchor, bool portrait) const {
    const auto& name = registry_.get<ModelPart>(id);
    const auto& local = registry_.get<ModelLocalTransform>(id);
    const auto& mesh = registry_.get<ModelMesh>(id);
    const auto& material = registry_.get<ModelMaterial>(id);
    const auto& binding = registry_.get<skeletal::BoneAttachment>(id);
    battlefield_content::Part part{name.id, mesh.shape, {}, {1, 1, 1}, material.kind,
      tint(material.tint, name.id, member, hostile), material.repeat, mesh.vertices, material.texture};
    const float facing = hostile && !portrait ? -1.f : 1.f;
    const auto world = skeletal::actor_world(anchor, proportions(member.entity, hostile), facing);
    const auto matrix = world * animation_.attachment_matrix(binding, skeletal::trs(local.position, local.scale));
    return {part, skeletal::RigidTransform{matrix}, material.detail};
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
  [[nodiscard]] BattlefieldOccupant occupant_for(entt::entity owner, BattlefieldVisual visual = {}) const {
    if (owner == entt::null) return {};
    const auto& model = registry_.get<ModelAssignment>(owner);
    const auto* playback = registry_.try_get<skeletal::AnimationPlayback>(owner);
    float sweep = 0.f;
    if (playback && !playback->frozen &&
        (playback->role() == skeletal::Role::Attack ||
         (playback->base.clip && playback->base.clip->role == skeletal::Role::Attack))) {
      const auto phase = playback->base.phase(sampled_.seconds);
      sweep = std::max(0.f, 1.f - std::abs(phase - 0.55F) * 6.f);
    }
    return {model.entity, model.alive, model.appearance, model.monster, std::move(visual), sweep, owner};
  }

  std::string_view arena_{fl::primitives::arena_ids[0][0]};
};
}
