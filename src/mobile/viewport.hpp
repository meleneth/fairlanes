#pragma once
#include <SDL3/SDL.h>
#include "layout.hpp"
#include "combat_composition.hpp"

namespace fl::mobile {
// Query with identity rendering transform so SDL returns output-pixel bounds.
// Use the same viewport and scale for rendering and SDL event conversion.
inline bool configure_canvas(SDL_Renderer* renderer, bool responsive = false, Rect* logical = nullptr) {
  if (!SDL_SetRenderScale(renderer, 1.0F, 1.0F) ||
      !SDL_SetRenderViewport(renderer, nullptr)) return false;
  SDL_Rect safe{};
  if (!SDL_GetRenderSafeArea(renderer, &safe)) {
    if (!SDL_GetRenderOutputSize(renderer, &safe.w, &safe.h)) return false;
    safe.x = 0;
    safe.y = 0;
  }
  const Rect safe_bounds{static_cast<float>(safe.x), static_cast<float>(safe.y),
                         static_cast<float>(safe.w), static_cast<float>(safe.h)};
  if (responsive) {
    const auto metrics = responsive_canvas(safe_bounds);
    if (metrics.scale <= 0) return false;
    const SDL_Rect viewport{static_cast<int>(safe_bounds.x / metrics.scale),
                            static_cast<int>(safe_bounds.y / metrics.scale),
                            static_cast<int>(metrics.bounds.w), static_cast<int>(metrics.bounds.h)};
    if (logical) *logical = {0, 0, static_cast<float>(viewport.w), static_cast<float>(viewport.h)};
    return SDL_SetRenderScale(renderer, metrics.scale, metrics.scale) &&
           SDL_SetRenderViewport(renderer, &viewport);
  }
  if (logical) *logical = {0, 0, static_cast<float>(width), static_cast<float>(height)};
  const auto canvas = portrait_canvas(safe_bounds);
  const float scale_x = canvas.w / static_cast<float>(width);
  const float scale_y = canvas.h / static_cast<float>(height);
  if (scale_x <= 0 || scale_y <= 0) return false;
  // SDL stores viewport coordinates in render units, not output pixels.
  // Changing scale also rescales the existing viewport. Convert the fitted
  // pixel origin back to render units and keep the extent in logical units.
  const SDL_Rect viewport{static_cast<int>(canvas.x / scale_x),
                          static_cast<int>(canvas.y / scale_y), width, height};
  return SDL_SetRenderScale(renderer, scale_x, scale_y) &&
         SDL_SetRenderViewport(renderer, &viewport);
}
} // namespace fl::mobile
