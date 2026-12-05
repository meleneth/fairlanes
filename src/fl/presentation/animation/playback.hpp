#pragma once

#include "fl/presentation/animation/assets.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <boost/sml.hpp>
#include <entt/entity/registry.hpp>
#include <ozz/animation/runtime/blending_job.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>

namespace fl::presentation::animation {
using Time = double; // continuous presentation seconds

struct Attack {
  std::string_view clip{};
};
struct Cast {
  std::string_view clip{};
};
struct Hit {};
struct Die {};
struct Revive {
  std::string_view clip{};
};
struct Celebrate {
  std::string_view clip{};
};
struct IdleVariation {
  const Clip* alternate{};
  double phase{};
};
struct ClipCompleted {
  entt::entity actor;
  std::string_view clip;
  std::uint64_t instance;
  Time time;
};
struct EncounterEnded {};
struct ActionEnded {};
struct BeginRevival {};

namespace playback {
struct Idle {};
struct Attacking {};
struct Casting {};
struct Dead {};
struct Celebrating {};
struct Rising {};
struct Recovering {};

struct Table {
  auto operator()() const {
    using namespace boost::sml;
    return make_transition_table(
        *state<Idle> + event<Attack> = state<Attacking>, state<Idle> + event<Cast> = state<Casting>,
        state<Attacking> + event<Cast> = state<Casting>,
        state<Attacking> + event<ActionEnded> = state<Recovering>,
        state<Casting> + event<ActionEnded> = state<Recovering>,
        state<Recovering> + event<Attack> = state<Attacking>,
        state<Recovering> + event<Cast> = state<Casting>,
        state<Recovering> + event<ClipCompleted> = state<Idle>,
        state<Recovering> + event<EncounterEnded> = state<Idle>,
        state<Recovering> + event<Die> = state<Dead>,
        state<Recovering> + event<Celebrate> = state<Celebrating>,
        state<Attacking> + event<ClipCompleted> = state<Idle>,
        state<Casting> + event<ClipCompleted> = state<Idle>,
        state<Attacking> + event<EncounterEnded> = state<Idle>,
        state<Casting> + event<EncounterEnded> = state<Idle>,
        state<Idle> + event<Die> = state<Dead>, state<Attacking> + event<Die> = state<Dead>,
        state<Casting> + event<Die> = state<Dead>, state<Dead> + event<Revive> = state<Idle>,
        state<Dead> + event<BeginRevival> = state<Rising>,
        state<Rising> + event<ClipCompleted> = state<Idle>,
        state<Rising> + event<Attack> = state<Attacking>, state<Rising> + event<Cast> = state<Casting>,
        state<Rising> + event<Die> = state<Dead>,
        state<Idle> + event<Celebrate> = state<Celebrating>,
        state<Attacking> + event<Celebrate> = state<Celebrating>,
        state<Casting> + event<Celebrate> = state<Celebrating>,
        state<Celebrating> + event<ClipCompleted> = state<Idle>,
        state<Celebrating> + event<Attack> = state<Attacking>,
        state<Celebrating> + event<Cast> = state<Casting>,
        state<Celebrating> + event<Die> = state<Dead>);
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
  std::uint64_t instance{};
  bool completed{};

  [[nodiscard]] Time elapsed(Time now) const;
  [[nodiscard]] Time deadline() const;
  [[nodiscard]] Time time_at(Time clip_elapsed) const;
  [[nodiscard]] float phase(Time now) const;
  void start_clip(const Clip* next, Time now, Time speed, std::uint64_t identity);
  void change_speed(Time now, Time speed);
};

struct AnimationPlayback {
  boost::sml::sm<playback::Table> machine;
  ClipCursor base;
  IdleVariation idle_variation;
  std::vector<ClipCursor> additive;
  Time evaluated_at{};
  Time transition_anchor{};
  Time transition_elapsed{};
  float transition_duration{};
  Time speed{1};
  bool frozen{};

  [[nodiscard]] Role role() const;
  [[nodiscard]] Time blend_elapsed(Time now) const;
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
  Time sampled_at{};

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
  std::uint64_t instance;
  // Inclusive first and last crossings. Period is zero for a single crossing.
  Time time;
  Time last_time;
  Time period;
};
using PlaybackEvent = std::variant<ClipCompleted, MarkerReached>;

class AnimationSystem {
  entt::registry& registry_;
  std::function<void(const PlaybackEvent&)> events_;
  struct PendingMarker {
    MarkerReached event;
    std::size_t order;
  };
  std::vector<PendingMarker> markers_;
  std::uint64_t next_association_{}, next_clip_instance_{};

  [[nodiscard]] const Clip* action_clip(entt::entity actor, Role role,
                                        std::string_view choice) const;

  void collect_markers(entt::entity actor, ClipCursor& cursor, Time now);
  void report_markers();
  ClipCompleted complete(entt::entity actor, ClipCursor& cursor, Time due) const;
  void begin_base(entt::entity actor, const Clip* next, Time now, bool immediate = false);
  void advance(entt::entity actor, Time now);
  void sample(entt::entity actor, Time now);
  void start_additive(entt::entity actor, const Clip& clip, Time now);

public:
  // Observers receive a value for the current crossing and can enqueue work
  // for later. They must not mutate the animation world during dispatch.
  explicit AnimationSystem(entt::registry& registry,
                           std::function<void(const PlaybackEvent&)> events = {})
      : registry_{registry}, events_{std::move(events)} {}

  void assign(entt::entity actor, const Rig& rig, Time now, bool alive = true, IdleVariation variation = {});
  void release(entt::entity actor);
  void request(entt::entity actor, Attack, Time now);
  void request(entt::entity actor, Cast, Time now);
  void request(entt::entity actor, Hit, Time now);
  void request(entt::entity actor, ActionEnded, Time now);
  void request(entt::entity actor, Die, Time now);
  void request(entt::entity actor, Revive, Time now);
  void request(entt::entity actor, Celebrate, Time now);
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
