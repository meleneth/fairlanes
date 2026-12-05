#include "fl/presentation/animation/assets.hpp"

#include "battlefield_rigs.hpp"
#include "manyfold/rig.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <ozz/animation/runtime/local_to_model_job.h>

namespace fl::presentation::animation {
namespace {
using ozz::math::simd_float4::Load;
using ozz::math::StorePtrU;

Role read_role(std::string_view role) {
  if (role == "-") return Role::Custom;
  if (role == "idle") return Role::Idle;
  if (role == "attack") return Role::Attack;
  if (role == "cast") return Role::Cast;
  if (role == "death") return Role::Death;
  if (role == "hit") return Role::Hit;
  throw std::runtime_error("unknown playback role " + std::string(role));
}

std::size_t base_index(Role role) {
  return static_cast<std::size_t>(role) - static_cast<std::size_t>(Role::Idle);
}

void install_clip(manyfold::Clip&& source, Rig& rig) {
  auto& clip = rig.clips.emplace_back();
  clip.role = read_role(source.role);
  clip.layer = std::move(source.layer);
  clip.loop = source.loop;
  clip.additive = source.additive;
  clip.rate = source.rate;
  clip.transition = source.transition;
  clip.motion = std::move(source.motion);
  if (!source.mask.empty()) {
    std::vector<std::array<float, 4>> weights(static_cast<std::size_t>(rig.skeleton.num_soa_joints()));
    for (const auto& [joint, weight] : source.mask) weights[joint / 4][joint % 4] = weight;
    for (const auto& row : weights) clip.weights.push_back(Load(row[0], row[1], row[2], row[3]));
  }
  for (auto& [name, time] : source.markers) clip.markers.push_back({std::move(name), time});
  if (clip.additive) {
    if (clip.role != Role::Custom && clip.role != Role::Hit)
      throw std::runtime_error("additive layer has a base role");
    if (std::find(rig.additive_layers.begin(), rig.additive_layers.end(), clip.layer) == rig.additive_layers.end())
      rig.additive_layers.push_back(clip.layer);
    if (clip.role == Role::Hit) rig.hit_layers.push_back(&clip);
  } else if (clip.role != Role::Custom) {
    if (clip.role == Role::Hit) throw std::runtime_error("hit clip requires an additive layer");
    auto& slot = rig.base_roles[base_index(clip.role)];
    if (slot) throw std::runtime_error("duplicate base clip role");
    slot = &clip;
  }
}

void install_rig(manyfold::Rig&& source, Rig& rig) {
  rig.skeleton = std::move(source.skeleton);
  const auto joints = static_cast<std::size_t>(rig.skeleton.num_joints());
  rig.inverse_bind.resize(joints);
  ozz::animation::LocalToModelJob bind;
  bind.skeleton = &rig.skeleton;
  bind.input = rig.skeleton.joint_rest_poses();
  bind.output = ozz::make_span(rig.inverse_bind);
  if (!bind.Run()) throw std::runtime_error("invalid bind pose");
  for (auto& matrix : rig.inverse_bind) {
    ozz::math::SimdInt4 invertible;
    matrix = ozz::math::Invert(matrix, &invertible);
    if (!ozz::math::AreAllTrue1(invertible)) throw std::runtime_error("singular bind joint");
  }
  for (const auto& socket : source.sockets) {
    if (!rig.sockets.emplace(socket.name, Socket{socket.joint, Matrix::FromAffine(socket.local)}).second)
      throw std::runtime_error("duplicate socket " + socket.name);
  }
  rig.clips.reserve(source.clips.size());
  for (auto& clip : source.clips) install_clip(std::move(clip), rig);
  std::sort(rig.additive_layers.begin(), rig.additive_layers.end());
  std::sort(rig.hit_layers.begin(), rig.hit_layers.end(),
            [](const Clip* a, const Clip* b) { return a->layer < b->layer; });
}

Vector vector3(ozz::math::SimdFloat4 vector) {
  std::array<float, 4> data;
  StorePtrU(vector, data.data());
  return {data[0], data[1], data[2]};
}
}

const Clip* Rig::find(std::string_view name) const {
  const auto clip = std::find_if(clips.begin(), clips.end(), [name](const Clip& entry) {
    return entry.id() == name;
  });
  return clip != clips.end() ? &*clip : nullptr;
}

const Clip* Rig::base(Role role) const {
  if (role < Role::Idle || role > Role::Death) return nullptr;
  return base_roles[base_index(role)];
}

RigLibrary::RigLibrary() : RigLibrary(battlefield_rigs) {}

RigLibrary::RigLibrary(std::span<const unsigned char> bytes) {
  for (auto& source : manyfold::decode_rig_archive(std::as_bytes(bytes))) {
    const auto [entry, inserted] = rigs_.try_emplace(source.name);
    if (!inserted) throw std::runtime_error("duplicate animation rig " + source.name);
    try {
      install_rig(std::move(source), entry->second);
    } catch (const std::runtime_error& error) {
      throw std::runtime_error("animation rig " + source.name + " / " + error.what());
    }
  }
}

const Rig& RigLibrary::at(std::string_view name) const {
  const auto found = rigs_.find(name);
  if (found == rigs_.end()) throw std::runtime_error("missing animation rig " + std::string(name));
  return found->second;
}

Matrix trs(const Transform& value) {
  return Matrix::FromAffine(Load(value[0], value[1], value[2], 0.f),
                            Load(value[3], value[4], value[5], value[6]),
                            Load(value[7], value[8], value[9], 0.f));
}

Matrix trs(Vector position, Vector scale) {
  return Matrix::Translation(Load(position[0], position[1], position[2], 0.f)) *
         Matrix::Scaling(Load(scale[0], scale[1], scale[2], 0.f));
}

Matrix actor_world(Vector anchor, Vector proportions, float facing) {
  return trs(anchor, {proportions[0] * facing, proportions[1], proportions[2] * facing});
}

Vector point(const Matrix& matrix, Vector local) {
  return vector3(ozz::math::TransformPoint(matrix, Load(local[0], local[1], local[2], 1.f)));
}

RigidTransform::RigidTransform(Matrix matrix)
    : position{matrix}, normal_matrix{ozz::math::Transpose(ozz::math::Invert(matrix))} {}

Vector RigidTransform::normal(Vector local) const {
  return vector3(ozz::math::Normalize3(ozz::math::TransformVector(
      normal_matrix, Load(local[0], local[1], local[2], 0.f))));
}
}
