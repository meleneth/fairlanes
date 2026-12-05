#include "fl/presentation/animation/assets.hpp"

#include "battlefield_rigs.hpp"
#include "manyfold/animation/archive_format.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <ozz/animation/runtime/local_to_model_job.h>
#include <ozz/base/containers/string_archive.h>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include <ozz/base/maths/math_archive.h>

namespace fl::presentation::animation {
namespace {
using ozz::math::simd_float4::Load;
using ozz::math::StorePtrU;

Role read_role(const ozz::string& role) {
  if (role == "-") return Role::Custom;
  if (role == "idle") return Role::Idle;
  if (role == "attack") return Role::Attack;
  if (role == "cast") return Role::Cast;
  if (role == "death") return Role::Death;
  if (role == "hit") return Role::Hit;
  throw std::runtime_error("unknown playback role " + std::string(role.c_str()));
}

std::size_t base_index(Role role) {
  return static_cast<std::size_t>(role) - static_cast<std::size_t>(Role::Idle);
}

void read_clip(ozz::io::IArchive& input, Rig& rig) {
  auto& clip = rig.clips.emplace_back();
  ozz::string role, layer;
  std::uint32_t masks{}, markers{};
  input >> role;
  input >> layer;
  input >> clip.loop;
  input >> clip.additive;
  input >> clip.rate;
  input >> clip.transition;
  input >> masks;
  input >> markers;
  clip.role = read_role(role);
  clip.layer = layer.c_str();
  const auto joints = static_cast<std::size_t>(rig.skeleton.num_joints());
  if (masks > joints || markers > 1'000'000 ||
      !std::isfinite(clip.rate) || clip.rate <= 0 ||
      !std::isfinite(clip.transition) || clip.transition < 0)
    throw std::runtime_error("invalid clip metadata");
  if (masks != 0) {
    std::vector<std::array<float, 4>> weights(static_cast<std::size_t>(rig.skeleton.num_soa_joints()));
    for (std::uint32_t i = 0; i < masks; ++i) {
      std::uint32_t joint{};
      float weight{};
      input >> joint;
      input >> weight;
      if (joint >= joints || !(weight >= 0 && weight <= 1))
        throw std::runtime_error("invalid clip joint mask");
      weights[joint / 4][joint % 4] = weight;
    }
    for (const auto& row : weights) clip.weights.push_back(Load(row[0], row[1], row[2], row[3]));
  }
  for (std::uint32_t i = 0; i < markers; ++i) {
    ozz::string name;
    float time{};
    input >> name;
    input >> time;
    clip.markers.push_back({name.c_str(), time});
  }
  if (!input.TestTag<ozz::animation::Animation>()) throw std::runtime_error("missing ozz clip");
  input >> clip.motion;
  if (clip.motion.num_tracks() != rig.skeleton.num_joints() || !(clip.motion.duration() > 0))
    throw std::runtime_error("incompatible ozz clip " + std::string(clip.id()));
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

void read_rig(ozz::io::IArchive& input, Rig& rig) {
  if (!input.TestTag<ozz::animation::Skeleton>()) throw std::runtime_error("missing ozz skeleton");
  input >> rig.skeleton;
  if (rig.skeleton.num_joints() <= 0) throw std::runtime_error("invalid ozz skeleton");
  std::uint32_t sockets{}, clips{};
  input >> sockets;
  input >> clips;
  if (sockets > 1'000'000 || clips > 1'000'000) throw std::runtime_error("invalid rig record count");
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
  for (std::uint32_t i = 0; i < sockets; ++i) {
    ozz::string name;
    std::uint32_t joint{};
    ozz::math::Transform local;
    input >> name;
    input >> joint;
    input >> local;
    if (joint >= joints ||
        !rig.sockets.emplace(name.c_str(), Socket{joint, Matrix::FromAffine(local)}).second)
      throw std::runtime_error("invalid socket " + std::string(name.c_str()));
  }
  rig.clips.reserve(clips);
  for (std::uint32_t i = 0; i < clips; ++i) read_clip(input, rig);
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
  if (bytes.size() < 13) throw std::runtime_error("missing Fairlanes rig archive header");
  ozz::io::MemoryStream stream;
  if (stream.Write(bytes.data(), bytes.size()) != bytes.size() || stream.Seek(0, ozz::io::Stream::kSet) != 0)
    throw std::runtime_error("cannot read embedded Fairlanes rig archive");
  ozz::io::IArchive input{&stream};
  std::uint32_t magic{}, version{}, rigs{};
  input >> magic;
  input >> version;
  input >> rigs;
  if (magic != manyfold::animation::archive::magic || version != manyfold::animation::archive::version || rigs > 1'000'000)
    throw std::runtime_error("incompatible Fairlanes rig archive version");
  for (std::uint32_t i = 0; i < rigs; ++i) {
    ozz::string name;
    input >> name;
    const auto [entry, inserted] = rigs_.try_emplace(name.c_str());
    if (!inserted) throw std::runtime_error("duplicate animation rig " + std::string(name.c_str()));
    try {
      read_rig(input, entry->second);
    } catch (const std::runtime_error& error) {
      throw std::runtime_error("animation rig " + std::string(name.c_str()) + " / " + error.what());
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
