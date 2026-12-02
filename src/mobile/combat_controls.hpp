#pragma once
#include <array>
#include <string>
#include "widgets.hpp"

namespace fl::mobile {
inline void draw_settings_gear(SDL_Renderer* renderer, Rect bounds) {
  fill(renderer, bounds, theme::button);
  const float cx = bounds.x + bounds.w / 2;
  const float cy = bounds.y + bounds.h / 2;
  constexpr std::array<std::array<float, 2>, 8> directions{{
      {{1, 0}}, {{0.707F, 0.707F}}, {{0, 1}}, {{-0.707F, 0.707F}},
      {{-1, 0}}, {{-0.707F, -0.707F}}, {{0, -1}}, {{0.707F, -0.707F}}}};
  for (const auto& d : directions) {
    fill(renderer, {cx + d[0] * 12 - 3, cy + d[1] * 12 - 3, 6, 6}, theme::icon);
  }
  fill(renderer, {cx - 10, cy - 10, 20, 20}, theme::icon);
  fill(renderer, {cx - 5, cy - 5, 10, 10}, theme::button);
}

inline void draw_party_selector(SDL_Renderer* renderer, const std::array<Rect, party_slots>& tabs,
                                std::size_t selected, std::size_t available) {
  for (std::size_t i = 0; i < tabs.size(); ++i)
    button(renderer, tabs[i], "Party " + std::to_string(i + 1), i == selected, i < available);
}
struct TowerStatusModel {
  std::string party;
  std::string route;
  bool in_combat{};
};
inline void draw_tower_status(SDL_Renderer* renderer, Rect bounds, const TowerStatusModel& model) {
  const auto columns = static_cast<std::size_t>(std::max(0.0F, bounds.w) / 8);
  label(renderer, bounds.x, bounds.y, model.party.substr(0, columns));
  label(renderer, bounds.x, bounds.y + 14, model.route.substr(0, columns));
  label(renderer, bounds.x, bounds.y + 28,
        std::string(model.in_combat ? "In combat" : "Between encounters").substr(0, columns));
}
inline void draw_autoplay(SDL_Renderer* renderer, Rect bounds, bool enabled) {
  fill(renderer, bounds, enabled ? theme::selected : theme::button);
  label(renderer, bounds.x + 3, bounds.y + 3, enabled ? "Auto ON" : "Auto OFF");
}
} // namespace fl::mobile
