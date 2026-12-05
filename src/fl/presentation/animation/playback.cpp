#include "fl/presentation/animation/playback.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include <ozz/animation/runtime/local_to_model_job.h>

namespace fl::presentation::animation {
namespace {
auto locals(const LocalPose& pose) {
  return ozz::make_span(pose);
}

void sample_clip(const ClipCursor& cursor, Time now, LayerSample& sample) {
  ozz::animation::SamplingJob job;
  job.animation = &cursor.clip->motion;
  job.context = sample.context.get();
  job.ratio = cursor.phase(now);
  job.output = ozz::make_span(sample.locals);
  if (!job.Run()) throw std::logic_error("invalid ozz sampling buffers");
}

void blend(const Rig& rig, ozz::span<const ozz::animation::BlendingJob::Layer> base,
           ozz::span<const ozz::animation::BlendingJob::Layer> additive, LocalPose& output) {
  ozz::animation::BlendingJob job;
  job.layers = base;
  job.additive_layers = additive;
  job.rest_pose = rig.skeleton.joint_rest_poses();
  job.output = ozz::make_span(output);
  if (!job.Run()) throw std::logic_error("invalid ozz blending buffers");
}

void evaluate_base(const Rig& rig, const AnimationPlayback& state, SkeletonPose& pose, Time now) {
  if (!state.base.clip) {
    auto rest = rig.skeleton.joint_rest_poses();
    std::copy(rest.begin(), rest.end(), pose.blended_base.begin());
    return;
  }
  sample_clip(state.base, now, pose.base);
  const float mix = state.transition_duration > 0
                        ? static_cast<float>(std::clamp(
                              (now - state.transition_started) / state.transition_duration, 0., 1.))
                        : 1.f;
  const ozz::animation::BlendingJob::Layer layers[] = {{1.f - mix, locals(pose.outgoing), {}},
                                                       {mix, locals(pose.base.locals), {}}};
  blend(rig, ozz::make_span(layers), {}, pose.blended_base);
}
} // namespace

Time ClipCursor::elapsed(Time now) const {
  return elapsed_at_start + std::max(0., now - start) * rate;
}

Time ClipCursor::deadline() const {
  if (!clip || clip->loop) return std::numeric_limits<Time>::infinity();
  return start + (clip->motion.duration() - elapsed_at_start) / rate;
}

float ClipCursor::phase(Time now) const {
  if (!clip) return 0;
  const auto duration = static_cast<Time>(clip->motion.duration());
  if (clip->loop) return static_cast<float>(std::fmod(elapsed(now), duration) / duration);
  return static_cast<float>(std::clamp(elapsed(now) / duration, 0., 1.));
}

void ClipCursor::start_clip(const Clip* next, Time now, Time speed) {
  *this = ClipCursor{next, now, 0, next ? speed * next->rate : speed};
}

void ClipCursor::change_speed(Time now, Time speed) {
  elapsed_at_start = elapsed(now);
  start = now;
  rate = clip ? speed * clip->rate : speed;
}

Role AnimationPlayback::role() const {
  if (machine.is(boost::sml::state<playback::Dead>)) return Role::Death;
  if (machine.is(boost::sml::state<playback::Attacking>)) return Role::Attack;
  if (machine.is(boost::sml::state<playback::Casting>)) return Role::Cast;
  return Role::Idle;
}

SkeletonPose::SkeletonPose(const Rig& rig) {
  const auto joints = rig.skeleton.num_joints();
  const auto rest = rig.skeleton.joint_rest_poses();
  base.locals.assign(rest.begin(), rest.end());
  base.context = std::make_unique<ozz::animation::SamplingJob::Context>(joints);
  outgoing = base.locals;
  blended_base = base.locals;
  blended = base.locals;
  model_joints.resize(static_cast<std::size_t>(joints));
  additive.resize(rig.additive_layers.size());
  additive_inputs.resize(rig.additive_layers.size());
  for (auto& layer : additive) {
    layer.locals.resize(rest.size());
    layer.context = std::make_unique<ozz::animation::SamplingJob::Context>(joints);
  }
}

void AnimationSystem::assign(entt::entity actor, const Rig& rig, Time now, bool alive) {
  if (const auto* ref = registry_.try_get<SkeletonRef>(actor); ref && ref->rig == &rig) return;
  release(actor);
  registry_.emplace<SkeletonRef>(actor, &rig, ++next_association_);
  registry_.emplace<SkeletonPose>(actor, rig);
  auto& state = registry_.emplace<AnimationPlayback>(actor);
  state.evaluated_at = now;
  state.additive.resize(rig.additive_layers.size());
  if (!alive) state.machine.process_event(Die{});
  begin_base(actor, rig.base(state.role()), now, true);
  if (!alive && state.base.clip) {
    state.base.elapsed_at_start = state.base.clip->motion.duration();
    state.base.reported = state.base.elapsed_at_start;
  }
  sample(actor, now);
}

void AnimationSystem::release(entt::entity actor) {
  registry_.remove<AnimationPlayback, SkeletonPose, SkeletonRef>(actor);
}

void AnimationSystem::begin_base(entt::entity actor, const Clip* next, Time now, bool immediate) {
  const auto& rig = *registry_.get<SkeletonRef>(actor).rig;
  auto& state = registry_.get<AnimationPlayback>(actor);
  auto& pose = registry_.get<SkeletonPose>(actor);
  evaluate_base(rig, state, pose, now);
  std::copy(pose.blended_base.begin(), pose.blended_base.end(), pose.outgoing.begin());
  state.transition_started = now;
  state.transition_duration = immediate || !next ? 0.f : next->transition;
  state.base.start_clip(next, now, state.speed);
  if (!immediate) report_markers(actor, state.base, now);
}

void AnimationSystem::report_markers(entt::entity actor, ClipCursor& cursor, Time now) const {
  if (!marker_sink_ || !cursor.clip || cursor.clip->markers.empty()) return;
  const auto& clip = *cursor.clip;
  const auto duration = static_cast<Time>(clip.motion.duration());
  const auto until = !clip.loop && now >= cursor.deadline() ? duration : cursor.elapsed(now);
  const auto since = cursor.reported;
  for (auto cycle = clip.loop ? std::floor(std::max(0., since) / duration) * duration : 0.;
       cycle <= until; cycle += duration) {
    for (const auto& marker : clip.markers) {
      const auto time = cycle + marker.time;
      if (since < time && time <= until)
        marker_sink_({actor, clip.id(), marker.name,
                      cursor.start + (time - cursor.elapsed_at_start) / cursor.rate});
    }
    if (!clip.loop) break;
  }
  cursor.reported = until;
}

void AnimationSystem::advance(entt::entity actor, Time now) {
  auto& state = registry_.get<AnimationPlayback>(actor);
  now = std::max(now, state.evaluated_at);
  const auto due = state.base.deadline();
  if (now >= due && (state.role() == Role::Attack || state.role() == Role::Cast)) {
    report_markers(actor, state.base, due);
    state.machine.process_event(ClipCompleted{});
    begin_base(actor, registry_.get<SkeletonRef>(actor).rig->base(state.role()), due);
  }
  report_markers(actor, state.base, now);
  for (auto& layer : state.additive) {
    report_markers(actor, layer, now);
    if (now >= layer.deadline()) layer = {};
  }
  state.evaluated_at = now;
}

const Clip* AnimationSystem::action_clip(entt::entity actor, Role role,
                                         std::string_view choice) const {
  const auto& rig = *registry_.get<SkeletonRef>(actor).rig;
  if (choice.empty()) return rig.base(role);
  const auto* clip = rig.find(choice);
  if (!clip || clip->additive || clip->loop || (clip->role != Role::Custom && clip->role != role))
    throw std::invalid_argument("incompatible action clip " + std::string(choice));
  return clip;
}

void AnimationSystem::request(entt::entity actor, Attack event, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  const auto* clip = action_clip(actor, Role::Attack, event.clip);
  advance(actor, now);
  if (clip && state->machine.process_event(event)) begin_base(actor, clip, state->evaluated_at);
}

void AnimationSystem::request(entt::entity actor, Cast event, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  const auto* clip = action_clip(actor, Role::Cast, event.clip);
  advance(actor, now);
  if (clip && state->machine.process_event(event)) begin_base(actor, clip, state->evaluated_at);
}

void AnimationSystem::request(entt::entity actor, Hit, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  advance(actor, now);
  if (state->role() == Role::Death) return;
  for (const auto* clip : registry_.get<SkeletonRef>(actor).rig->hit_layers)
    start_additive(actor, *clip, state->evaluated_at);
}

void AnimationSystem::request(entt::entity actor, Die event, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  advance(actor, now);
  if (!state->machine.process_event(event)) return;
  state->frozen = false;
  std::fill(state->additive.begin(), state->additive.end(), ClipCursor{});
  begin_base(actor, registry_.get<SkeletonRef>(actor).rig->base(state->role()),
             state->evaluated_at);
}

void AnimationSystem::request(entt::entity actor, Revive event, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  advance(actor, now);
  if (!state->machine.process_event(event)) return;
  begin_base(actor, registry_.get<SkeletonRef>(actor).rig->base(state->role()),
             state->evaluated_at);
}

void AnimationSystem::start_additive(entt::entity actor, const Clip& clip, Time now) {
  auto& state = registry_.get<AnimationPlayback>(actor);
  const auto& names = registry_.get<SkeletonRef>(actor).rig->additive_layers;
  const auto it = std::find(names.begin(), names.end(), clip.layer);
  auto& cursor = state.additive[static_cast<std::size_t>(it - names.begin())];
  // One reaction per layer during its lifetime. Simultaneous hits coalesce.
  if (cursor.clip) return;
  cursor.start_clip(&clip, now, state.speed);
  report_markers(actor, cursor, now);
}

void AnimationSystem::play_additive(entt::entity actor, std::string_view id, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  const auto* clip = registry_.get<SkeletonRef>(actor).rig->find(id);
  if (!clip || !clip->additive)
    throw std::invalid_argument("unknown additive clip " + std::string(id));
  advance(actor, now);
  if (state->role() != Role::Death) start_additive(actor, *clip, state->evaluated_at);
}

void AnimationSystem::stop_additive(entt::entity actor, std::string_view layer, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  const auto& layers = registry_.get<SkeletonRef>(actor).rig->additive_layers;
  const auto found = std::find(layers.begin(), layers.end(), layer);
  if (found == layers.end())
    throw std::invalid_argument("unknown additive layer " + std::string(layer));
  advance(actor, now);
  state->additive[static_cast<std::size_t>(found - layers.begin())] = {};
}

void AnimationSystem::speed(entt::entity actor, Time multiplier, Time now) {
  if (!std::isfinite(multiplier) || multiplier < 0.001 || multiplier > 1000.)
    throw std::invalid_argument("animation rate must be in [0.001, 1000]");
  auto& state = registry_.get<AnimationPlayback>(actor);
  advance(actor, now);
  state.base.change_speed(state.evaluated_at, multiplier);
  for (auto& layer : state.additive) layer.change_speed(state.evaluated_at, multiplier);
  state.speed = multiplier;
}

void AnimationSystem::freeze(entt::entity actor, bool frozen, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state || state->role() == Role::Death || state->frozen == frozen) return;
  advance(actor, now);
  if (frozen) sample(actor, state->evaluated_at);
  state->frozen = frozen;
}

void AnimationSystem::end_encounter(entt::entity actor, Time now) {
  auto* state = registry_.try_get<AnimationPlayback>(actor);
  if (!state) return;
  advance(actor, now);
  state->frozen = false;
  std::fill(state->additive.begin(), state->additive.end(), ClipCursor{});
  if (state->machine.process_event(EncounterEnded{}))
    begin_base(actor, registry_.get<SkeletonRef>(actor).rig->base(state->role()),
               state->evaluated_at);
}

void AnimationSystem::sample(entt::entity actor, Time now) {
  const auto& rig = *registry_.get<SkeletonRef>(actor).rig;
  const auto& state = registry_.get<AnimationPlayback>(actor);
  auto& pose = registry_.get<SkeletonPose>(actor);
  evaluate_base(rig, state, pose, now);
  std::size_t count = 0;
  for (std::size_t index = 0; index < state.additive.size(); ++index) {
    const auto& layer = state.additive[index];
    if (!layer.clip) continue;
    auto& layer_pose = pose.additive[index];
    sample_clip(layer, now, layer_pose);
    float weight = 1;
    if (layer.clip->transition > 0) {
      const auto fade = static_cast<Time>(layer.clip->transition);
      const auto elapsed = layer.elapsed(now);
      const auto edge =
          layer.clip->loop ? elapsed : std::min(elapsed, layer.clip->motion.duration() - elapsed);
      weight = static_cast<float>(std::clamp(edge / fade, 0., 1.));
    }
    pose.additive_inputs[count++] = {weight, locals(layer_pose.locals),
                                     ozz::make_span(std::as_const(layer.clip->weights))};
  }
  const ozz::animation::BlendingJob::Layer base[]{{1.f, locals(pose.blended_base), {}}};
  if (count != 0)
    blend(rig, ozz::make_span(base), {pose.additive_inputs.data(), count}, pose.blended);
  ozz::animation::LocalToModelJob job;
  job.skeleton = &rig.skeleton;
  job.input = count != 0 ? locals(pose.blended) : locals(pose.blended_base);
  job.output = ozz::make_span(pose.model_joints);
  if (!job.Run()) throw std::logic_error("invalid ozz local-to-model buffers");
}

void AnimationSystem::evaluate(Time now) {
  for (auto actor : registry_.view<AnimationPlayback>()) {
    advance(actor, now);
    const auto& state = registry_.get<AnimationPlayback>(actor);
    if (!state.frozen) sample(actor, state.evaluated_at);
  }
}

BoneAttachment AnimationSystem::bind(entt::entity actor, std::string_view target,
                                     const Transform& offset, bool socket_space) const {
  const auto& ref = registry_.get<SkeletonRef>(actor);
  const auto& rig = *ref.rig;
  Socket socket{0, Matrix::identity()};
  if (const auto found = rig.sockets.find(target); found != rig.sockets.end()) {
    socket = found->second;
  } else {
    const auto names = rig.skeleton.joint_names();
    const auto joint = std::find_if(names.begin(), names.end(),
                                    [target](const char* name) { return target == name; });
    if (joint == names.end())
      throw std::runtime_error("missing joint or socket " + std::string(target));
    socket.joint = static_cast<std::size_t>(joint - names.begin());
  }
  auto local = socket.local * trs(offset);
  if (!socket_space)
    local = local * ozz::math::Invert(socket.local) * rig.inverse_bind[socket.joint];
  return {actor, ref.association, socket.joint, local};
}

Matrix AnimationSystem::attachment_matrix(const BoneAttachment& binding,
                                          const Matrix& mesh_local) const {
  const auto* owner = registry_.try_get<SkeletonRef>(binding.owner);
  if (!owner || owner->association != binding.association)
    throw std::logic_error("stale skeletal attachment");
  const auto& pose = registry_.get<SkeletonPose>(binding.owner);
  return pose.model_joints[binding.joint] * binding.joint_from_mesh * mesh_local;
}
} // namespace fl::presentation::animation
