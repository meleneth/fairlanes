#pragma once
#include "fl/presentation/decal_metadata.hpp"
#include "fl/widgets/effects/flame_wave.hpp"

namespace fl::widgets::effects {
class DecalAnimation {
public:
  virtual ~DecalAnimation() = default;
  [[nodiscard]] virtual Frame render(float progress) const = 0;
  [[nodiscard]] virtual float duration_seconds() const = 0;
  [[nodiscard]] virtual std::string_view name() const = 0;
  [[nodiscard]] virtual fl::presentation::DecalAnimationKind kind() const = 0;
};
[[nodiscard]] std::shared_ptr<const DecalAnimation>
make_decal_animation(fl::presentation::DecalAnimationKind kind, int width, int height, fl::presentation::DecalConfig config = {});
} // namespace fl::widgets::effects
