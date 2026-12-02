#pragma once
#include <entt/entity/entity.hpp>
#include <entt/entity/fwd.hpp>

#include "fl/context.hpp"

namespace fl::presentation {
class CombatLog;
}
namespace fl::ecs::components {

struct TrackXP {
  static constexpr int BASE_XP_VALUE = 256;

  int level_ = 1;
  int xp_ = 0;
  int next_level_at = BASE_XP_VALUE * ((level_ + 1) * (level_ + 2)) / 2;

  TrackXP(TrackXP&&) noexcept = default;
  TrackXP& operator=(TrackXP&&) = default;
  TrackXP(const TrackXP&) = delete;
  TrackXP& operator=(const TrackXP&) = delete;

  /// Closed-form XP curve: sum_{i=1}^{n} i * BASE_XP_VALUE
  int xp_for_level(int level_calc);
  explicit TrackXP(fl::context::EntityCtx ctx, int starting_xp);

  void add_xp(entt::handle self, int amount);
  void rebind_context(fl::context::EntityCtx ctx) { ctx_ = ctx; }

private:
  fl::context::EntityCtx ctx_;
};

} // namespace fl::ecs::components
