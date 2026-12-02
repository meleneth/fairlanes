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
  if (bounds.w < 16 || bounds.h < 26) return;
  const auto columns=static_cast<std::size_t>((bounds.w-4)/theme::glyph_width);
  const auto ratio=static_cast<float>(model.hp)/static_cast<float>(std::max(1,model.max_hp));
  const auto color=model.hostile ? theme::hostile : theme::health;
  label(renderer,bounds.x+2,bounds.y+2,model.name.substr(0,columns));
  meter(renderer,{bounds.x+2,bounds.y+17,bounds.w-4,6},ratio,color);
  if(model.atb) meter(renderer,{bounds.x+2,bounds.y+25,bounds.w-4,3},*model.atb,theme::charge);
}
} // namespace fl::mobile
