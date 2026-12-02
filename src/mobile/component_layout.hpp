#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include "layout.hpp"

namespace fl::mobile {
enum class Axis { Horizontal, Vertical };
struct Track {
  float minimum{};
  float flex{};
};
// Allocate fixed minima, then distribute remaining space by flex weight.
// If minima cannot fit, shrink proportionally rather than overlap.
template<std::size_t N>
[[nodiscard]] constexpr std::array<Rect, N> arrange(
    Rect bounds, Axis axis, const std::array<Track, N>& tracks, float gap = 0) noexcept {
  std::array<Rect, N> result{};
  if constexpr (N == 0) return result;
  const bool horizontal = axis == Axis::Horizontal;
  const float extent = std::max(0.0F, horizontal ? bounds.w : bounds.h);
  gap = N > 1 ? std::clamp(gap, 0.0F, extent / static_cast<float>(N - 1)) : 0;
  const float available = std::max(0.0F, extent - gap * static_cast<float>(N - 1));
  float minimum = 0;
  float weight = 0;
  for (const auto& track : tracks) {
    minimum += std::max(0.0F, track.minimum);
    weight += std::max(0.0F, track.flex);
  }
  const float shrink = minimum > available ? available / minimum : 1.0F;
  const float extra = std::max(0.0F, available - minimum);
  float cursor = horizontal ? bounds.x : bounds.y;
  for (std::size_t i = 0; i < N; ++i) {
    const float length = std::max(0.0F, tracks[i].minimum) * shrink +
        (weight > 0 ? extra * std::max(0.0F, tracks[i].flex) / weight : 0.0F);
    result[i] = horizontal ? Rect{cursor, bounds.y, length, bounds.h}
                           : Rect{bounds.x, cursor, bounds.w, length};
    cursor += length + gap;
  }
  return result;
}
[[nodiscard]] constexpr Rect inset(Rect bounds, float amount) noexcept {
  const float dx = std::clamp(amount, 0.0F, bounds.w / 2);
  const float dy = std::clamp(amount, 0.0F, bounds.h / 2);
  return {bounds.x + dx, bounds.y + dy, bounds.w - 2 * dx, bounds.h - 2 * dy};
}
} // namespace fl::mobile
