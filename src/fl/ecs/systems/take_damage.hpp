#pragma once
#include <entt/entity/registry.hpp>
#include "fl/presentation/rgb_color.hpp"

namespace fl::context {
struct AttackCtx;
}
namespace fl::ecs::systems {

class TakeDamage {
public:
  static int commit(fl::context::AttackCtx& ctx);
  static int commit(fl::context::AttackCtx& ctx, fl::presentation::RgbColor damage_number_color);
};

} // namespace fl::ecs::systems
