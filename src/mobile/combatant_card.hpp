#pragma once
#include <optional>
#include <string>
#include "widgets.hpp"

namespace fl::mobile {
struct CombatantModel {
  std::string name;
  int hp{};
  int max_hp{};
  std::optional<float> atb;
  std::string resources;
  bool hostile{};
};
inline void draw_combatant_card(SDL_Renderer* renderer, Rect bounds, const CombatantModel& model) {
  if (bounds.w < 48 || bounds.h < 53) return;
  fill(renderer, bounds, {30, 43, 55});
  fill(renderer, {bounds.x + 5, bounds.y + 5, 24, 24},
       model.hostile ? Color{173, 91, 78} : Color{83, 155, 122});
  const auto columns = static_cast<std::size_t>((bounds.w - 39) / 8);
  label(renderer, bounds.x + 34, bounds.y + 6, model.name.substr(0, columns));
  label(renderer, bounds.x + 34, bounds.y + 20,
        (std::to_string(model.hp) + "/" + std::to_string(model.max_hp)).substr(0, columns));
  const auto ratio = static_cast<float>(model.hp) / static_cast<float>(std::max(1, model.max_hp));
  meter(renderer, {bounds.x + 5, bounds.y + bounds.h - 14, bounds.w - 10, 6}, ratio, {112, 190, 117});
  if (model.atb)
    meter(renderer, {bounds.x + 5, bounds.y + bounds.h - 6, bounds.w - 10, 3}, *model.atb, {100, 175, 230});
  label(renderer, bounds.x + 5, bounds.y + 30,
        model.resources.substr(0, static_cast<std::size_t>((bounds.w - 10) / 8)));
}
} // namespace fl::mobile
