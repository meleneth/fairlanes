#pragma once

#include <cstddef>
#include <optional>

namespace fl::mobile {
inline constexpr int width = 360;
inline constexpr int height = 640;
inline constexpr std::size_t party_slots = 5;
inline constexpr float tab_width = static_cast<float>(width) / party_slots;

struct Rect {
  float x, y, w, h;
  [[nodiscard]] constexpr bool contains(float px, float py) const noexcept {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
};
inline constexpr Rect autoplay_button{8, 574, 344, 40};
[[nodiscard]] constexpr Rect party_tab(std::size_t index) noexcept {
  return {static_cast<float>(index) * tab_width + 2, 33, tab_width - 4, 38};
}
enum class ActionKind { SelectParty, ToggleAutoplay };
struct Action { ActionKind kind; std::size_t party{}; };

[[nodiscard]] constexpr std::optional<Action> hit_test(float x, float y,
                                                        std::size_t available) noexcept {
  for (std::size_t i = 0; i < party_slots && i < available; ++i)
    if (party_tab(i).contains(x, y)) return Action{ActionKind::SelectParty, i};
  if (autoplay_button.contains(x, y)) return Action{ActionKind::ToggleAutoplay};
  return std::nullopt;
}
} // namespace fl::mobile
