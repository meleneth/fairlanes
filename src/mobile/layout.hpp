#pragma once

#include <algorithm>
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
// Fit the fixed logical canvas inside a physical-pixel safe area.
[[nodiscard]] constexpr Rect fit_canvas(Rect safe) noexcept {
  if (safe.w <= 0 || safe.h <= 0) return {safe.x, safe.y, 0, 0};
  const float scale = std::min(safe.w / static_cast<float>(width),
                               safe.h / static_cast<float>(height));
  const float w = static_cast<float>(width) * scale;
  const float h = static_cast<float>(height) * scale;
  return {safe.x + (safe.w - w) / 2, safe.y + (safe.h - h) / 2, w, h};
}
struct Point { float x, y; };
[[nodiscard]] constexpr std::optional<Point> canvas_point(Rect canvas, float x, float y) noexcept {
  if (!canvas.contains(x, y)) return std::nullopt;
  return Point{(x - canvas.x) * static_cast<float>(width) / canvas.w,
               (y - canvas.y) * static_cast<float>(height) / canvas.h};
}
inline constexpr Rect autoplay_button{8, 574, 344, 40};
[[nodiscard]] constexpr Rect party_tab(std::size_t index) noexcept {
  return {static_cast<float>(index) * tab_width + 2, 33, tab_width - 4, 38};
}
inline constexpr std::size_t member_slots = 5;
inline constexpr Rect back_button{8, 574, 344, 40};
[[nodiscard]] constexpr Rect hero_card(std::size_t index) noexcept {
  return {8, 178 + static_cast<float>(index) * 59, 164, 53};
}
enum class Screen { Combat, Character };
enum class ActionKind { SelectParty, ToggleAutoplay, InspectCharacter, Back };

struct Action { ActionKind kind; std::size_t party{}; };

[[nodiscard]] constexpr std::optional<Action> hit_test(float x, float y,
                                                        std::size_t available, std::size_t members = 0, Screen screen = Screen::Combat) noexcept {
  if (screen == Screen::Character) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    return std::nullopt;
  }
  for (std::size_t i = 0; i < party_slots && i < available; ++i)
    if (party_tab(i).contains(x, y)) return Action{ActionKind::SelectParty, i};
  for (std::size_t i = 0; i < member_slots && i < members; ++i)
    if (hero_card(i).contains(x, y)) return Action{ActionKind::InspectCharacter, i};
  if (autoplay_button.contains(x, y)) return Action{ActionKind::ToggleAutoplay};
  return std::nullopt;
}
} // namespace fl::mobile
