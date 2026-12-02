#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <string_view>
#include <string>
#include "layout.hpp"

namespace fl::mobile {
struct Color { Uint8 r, g, b; };
inline void fill(SDL_Renderer* renderer, Rect bounds, Color color) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
  const SDL_FRect area{bounds.x, bounds.y, bounds.w, bounds.h};
  SDL_RenderFillRect(renderer, &area);
}
inline void label(SDL_Renderer* renderer, float x, float y, std::string_view text, Color color = {240, 240, 230}) {
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
  const std::string terminated{text};
  SDL_RenderDebugText(renderer, x, y, terminated.c_str());
}
inline void button(SDL_Renderer* renderer, Rect bounds, std::string_view text,
                   bool selected = false, bool enabled = true) {
  fill(renderer, bounds, !enabled ? Color{40, 44, 48} :
      selected ? Color{62, 104, 84} : Color{40, 70, 85});
  label(renderer, bounds.x + 6, bounds.y + 8, text);
}
inline void meter(SDL_Renderer* renderer, Rect bounds, float fraction, Color color) {
  fill(renderer, bounds, {55, 65, 67});
  bounds.w *= std::clamp(fraction, 0.0F, 1.0F);
  fill(renderer, bounds, color);
}
} // namespace fl::mobile
