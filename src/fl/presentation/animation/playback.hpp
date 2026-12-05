#pragma once

#include "fl/presentation/animation/assets.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

#include <boost/sml.hpp>
#include <entt/entity/registry.hpp>
#include <ozz/animation/runtime/blending_job.h>
#include <ozz/animation/runtime/sampling_job.h>

namespace fl::presentation::animation {
using Time = double; // presentation seconds, derived from the session beat clock

struct Attack {
  std::string_view clip{};
};
struct Cast {
  std::string_view clip{};
};
struct Hit {};
struct Die {};
struct Revive {};
struct ClipCompleted {};
struct EncounterEnded {};

namespace playback {
struct Idle {};
struct Attacking {};
struct Casting {};
struct Dead {};

struct Table {
  auto operator()() const {
    using namespace boost::sml;
    return make_transition_table(
        *state<Idle> + event<Attack> = state<Attacking>, state<Idle> + event<Cast> = state<Casting>,
        state<Attacking> + event<Cast> = state<Casting>,
        state<Attacking> + event<ClipCompleted> = state<Idle>,
        state<Casting> + event<ClipCompleted> = state<Idle>,
        state<Attacking> + event<EncounterEnded> = state<Idle>,
        state<Casting> + event<EncounterEnded> = state<Idle>,
        state<Idle> + event<Die> = state<Dead>, state<Attacking> + event<Die> = state<Dead>,
        state<Casting> + event<Die> = state<Dead>, state<Dead> + event<Revive> = state<Idle>);
  }
};
} // namespace playback

struct SkeletonRef {
  const Rig* rig;
  std::uint64_t association;
};

struct ClipCursor {
  const Clip* clip{};
  Time start{};
  Time elapsed_at_start{};
  Time rate{1};
  Time reported{-1};

  [[nodiscard]] Time elapsed(Time now) const;
  [[nodiscard]] Time deadline() const;
  [[nodiscard]] float phase(Time now) const;
  void start_clip(const Clip* next, Time now, Time speed);
  void change_speed(Time now, Time speed);
};

struct AnimationPlayback {
  boost::sml::sm<playback::Table> machine;
  ClipCursor base;
  std::vector<ClipCursor> additive;
  Time evaluated_at{};
  Time transition_started{};
  float transition_duration{};
  Time speed{1};
  bool frozen{};

  [[nodiscard]] Role role() const;
};

using LocalPose = std::vector<ozz::math::SoaTransform>;
struct LayerSample {
  LocalPose locals;
  std::unique_ptr<ozz::animation::SamplingJob::Context> context;
};

struct SkeletonPose {
  LayerSample base;
  LocalPose outgoing, blended_base, blended;
  std::vector<LayerSample> additive;
  std::vector<ozz::animation::BlendingJob::Layer> additive_inputs;
  std::vector<Matrix> model_joints;

  explicit SkeletonPose(const Rig& rig);
};

// Bind once when a mesh or rig is assigned. The full EnTT handle includes the
// version of the owner; the association identifies this binding lifetime.
struct BoneAttachment {
  entt::entity owner;
  std::uint64_t association;
  std::size_t joint;
  Matrix joint_from_mesh;
};

struct MarkerReached {
  entt::entity actor;
  std::string_view clip;
  std::string_view marker;
  Time time;
};

class AnimationSystem {
  entt::registry& registry_;
  std::function<void(const MarkerReached&)> marker_sink_;
  std::uint64_t next_association_{};

  [[nodiscard]] const Clip* action_clip(entt::entity actor, Role role,
                                        std::string_view choice) const;

  void report_markers(entt::entity actor, ClipCursor& cursor, Time now) const;
  void begin_base(entt::entity actor, const Clip* next, Time now, bool immediate = false);
  void advance(entt::entity actor, Time now);
  void sample(entt::entity actor, Time now);
  void start_additive(entt::entity actor, const Clip& clip, Time now);

public:
  explicit AnimationSystem(entt::registry& registry,
                           std::function<void(const MarkerReached&)> marker_sink = {})
      : registry_{registry}, marker_sink_{std::move(marker_sink)} {}

  void assign(entt::entity actor, const Rig& rig, Time now, bool alive = true);
  void release(entt::entity actor);
  void request(entt::entity actor, Attack, Time now);
  void request(entt::entity actor, Cast, Time now);
  void request(entt::entity actor, Hit, Time now);
  void request(entt::entity actor, Die, Time now);
  void request(entt::entity actor, Revive, Time now);
  void play_additive(entt::entity actor, std::string_view clip, Time now);
  void stop_additive(entt::entity actor, std::string_view layer, Time now);
  void speed(entt::entity actor, Time multiplier, Time now);
  void freeze(entt::entity actor, bool frozen, Time now);
  void end_encounter(entt::entity actor, Time now);
  void evaluate(Time now);

  [[nodiscard]] BoneAttachment bind(entt::entity actor, std::string_view joint_or_socket,
                                    const Transform& offset, bool socket_space) const;
  [[nodiscard]] Matrix attachment_matrix(const BoneAttachment& binding,
                                         const Matrix& mesh_local) const;
};
} // namespace fl::presentation::animation
