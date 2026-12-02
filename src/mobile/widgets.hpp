#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <string_view>
#include <string>
#include "layout.hpp"
#include "theme.hpp"

namespace fl::mobile {

inline void clear_background(SDL_Renderer* renderer) {
  const auto color = theme::background;
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
  SDL_RenderClear(renderer);
}
inline void fill(SDL_Renderer* renderer, Rect bounds, Color color) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
  const SDL_FRect area{bounds.x, bounds.y, bounds.w, bounds.h};
  SDL_RenderFillRect(renderer, &area);
}
inline void label(SDL_Renderer* renderer, float x, float y, std::string_view text, Color color = theme::text) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
  const std::string terminated{text};
  SDL_RenderDebugText(renderer, x, y, terminated.c_str());
}
inline void button(SDL_Renderer* renderer, Rect bounds, std::string_view text,
                   bool selected = false, bool enabled = true) {
  fill(renderer, bounds, !enabled ? theme::disabled :
      selected ? theme::selected : theme::button);
  label(renderer, bounds.x + theme::button_text_x, bounds.y + theme::button_text_y, text);
}
inline void meter(SDL_Renderer* renderer, Rect bounds, float fraction, Color color) {
  fill(renderer, bounds, theme::meter_track);
  bounds.w *= std::clamp(fraction, 0.0F, 1.0F);
  fill(renderer, bounds, color);
}
} // namespace fl::mobile
