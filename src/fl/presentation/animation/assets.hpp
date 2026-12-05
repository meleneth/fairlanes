#pragma once

#include <array>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>
#include <ozz/base/maths/simd_math.h>

namespace fl::presentation::animation {
using Vector = std::array<float, 3>;
using Transform = std::array<float, 10>; // translation, quaternion xyzw, scale
using Matrix = ozz::math::Float4x4;

enum class Role { Custom, Idle, Attack, Cast, Death, Hit };

struct Marker {
  std::string name;
  float time;
};

struct Clip {
  ozz::animation::Animation motion;
  std::string layer;
  Role role{Role::Custom};
  bool loop{};
  bool additive{};
  float rate{1};
  float transition{};
  std::vector<ozz::math::SimdFloat4> weights;
  std::vector<Marker> markers;
  [[nodiscard]] std::string_view id() const { return motion.name(); }
};

struct Socket {
  std::size_t joint;
  Matrix local;
};

struct Rig {
  ozz::animation::Skeleton skeleton;
  std::map<std::string, Socket, std::less<>> sockets;
  std::vector<Clip> clips;
  std::vector<Matrix> inverse_bind;
  std::vector<std::string> additive_layers;
  std::array<const Clip*, 4> base_roles{};
  std::vector<const Clip*> hit_layers;

  [[nodiscard]] const Clip* find(std::string_view name) const;
  [[nodiscard]] const Clip* base(Role role) const;
};

class RigLibrary {
  std::map<std::string, Rig, std::less<>> rigs_;
public:
  RigLibrary();
  explicit RigLibrary(std::span<const unsigned char> bytes);
  RigLibrary(const RigLibrary&) = delete;
  RigLibrary& operator=(const RigLibrary&) = delete;
  [[nodiscard]] const Rig& at(std::string_view name) const;
};

[[nodiscard]] Matrix trs(const Transform& transform);
[[nodiscard]] Matrix trs(Vector position, Vector scale);
[[nodiscard]] Matrix actor_world(Vector anchor, Vector proportions, float facing);
[[nodiscard]] Vector point(const Matrix& matrix, Vector local);

struct RigidTransform {
  Matrix position;
  Matrix normal_matrix;
  explicit RigidTransform(Matrix matrix);
  [[nodiscard]] Vector normal(Vector local) const;
};
}
