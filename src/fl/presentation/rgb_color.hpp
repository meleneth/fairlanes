#pragma once
#include <algorithm>
#include <cstdint>

namespace fl::presentation {
struct RgbColor {
  std::uint8_t red{};
  std::uint8_t green{};
  std::uint8_t blue{};
  constexpr bool operator==(const RgbColor&) const = default;

  [[nodiscard]] static constexpr RgbColor interpolate(float t, RgbColor from,
                                                       RgbColor to) noexcept {
    t = std::clamp(t, 0.0F, 1.0F);
    if (t == 0.0F || from == to) return from;
    if (t == 1.0F) return to;
    const auto channel = [t](std::uint8_t a, std::uint8_t b) {
      return static_cast<std::uint8_t>(static_cast<float>(a) +
          t * (static_cast<float>(b) - static_cast<float>(a)));
    };
    return {channel(from.red, to.red), channel(from.green, to.green),
            channel(from.blue, to.blue)};
  }
};
} // namespace fl::presentation
