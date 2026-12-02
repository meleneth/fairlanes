#pragma once
#include <SDL3/SDL.h>
#include "layout.hpp"

namespace fl::mobile {
// Query with identity rendering transform so SDL returns output-pixel bounds.
// Use the same viewport and scale for rendering and SDL event conversion.
inline bool configure_canvas(SDL_Renderer* renderer) {
  if (!SDL_SetRenderScale(renderer, 1.0F, 1.0F) ||
      !SDL_SetRenderViewport(renderer, nullptr)) return false;
  SDL_Rect safe{};
  if (!SDL_GetRenderSafeArea(renderer, &safe)) {
    if (!SDL_GetRenderOutputSize(renderer, &safe.w, &safe.h)) return false;
    safe.x = 0;
    safe.y = 0;
  }
  const auto canvas = fit_canvas({static_cast<float>(safe.x), static_cast<float>(safe.y),
                                  static_cast<float>(safe.w), static_cast<float>(safe.h)});
  const float scale = canvas.w / static_cast<float>(width);
  if (scale <= 0) return false;
  // SDL viewport coordinates are relative to the current scale; establish
  // the pixel viewport first, then scale local drawing coordinates.
  const SDL_Rect viewport{static_cast<int>(canvas.x), static_cast<int>(canvas.y),
                          static_cast<int>(canvas.w), static_cast<int>(canvas.h)};
  if (viewport.w <= 0 || viewport.h <= 0) return false;
  return SDL_SetRenderViewport(renderer, &viewport) &&
         SDL_SetRenderScale(renderer, scale, scale);
}
} // namespace fl::mobile
