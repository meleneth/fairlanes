#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdexcept>
#include <cstdlib>
#include <algorithm>
#include <string_view>
#include <string>
#include "layout.hpp"
#include "theme.hpp"

namespace fl::mobile {

// One renderer-owned glyph atlas; retain fixed-width metrics for log markup.
class UiTypography {
public:
  explicit UiTypography(SDL_Renderer* renderer) {
    if (!TTF_Init()) throw std::runtime_error(SDL_GetError());
    const char* override_path = std::getenv("FAIRLANES_UI_FONT");
    if (override_path) font_ = TTF_OpenFont(override_path, 13.0F);
#ifdef __ANDROID__
    if (!font_) font_ = TTF_OpenFont("/system/fonts/RobotoMono-Regular.ttf", 13.0F);
    if (!font_) font_ = TTF_OpenFont("/system/fonts/DroidSansMono.ttf", 13.0F);
#else
    if (!font_) font_ = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 13.0F);
    if (!font_) font_ = TTF_OpenFont("/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf", 13.0F);
#endif
    if (font_) engine_ = TTF_CreateRendererTextEngine(renderer);
    if (!font_ || !engine_) {
      if (font_) TTF_CloseFont(font_);
      TTF_Quit();
      throw std::runtime_error("Cannot initialize Fairlanes TrueType typography");
    }
    active_ = this;
  }
  ~UiTypography() {
    active_ = nullptr;
    TTF_DestroyRendererTextEngine(engine_);
    TTF_CloseFont(font_);
    TTF_Quit();
  }
  UiTypography(const UiTypography&) = delete;
  UiTypography& operator=(const UiTypography&) = delete;
  static void draw(float x, float y, std::string_view value, Color color) {
    if (!active_ || value.empty()) return;
    auto* text = TTF_CreateText(active_->engine_, active_->font_, value.data(), value.size());
    if (!text) return;
    TTF_SetTextColor(text, color.r, color.g, color.b, 255);
    TTF_DrawRendererText(text, x, y);
    TTF_DestroyText(text);
  }
private:
  inline static UiTypography* active_{};
  TTF_Font* font_{};
  TTF_TextEngine* engine_{};
};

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
  (void)renderer;
  UiTypography::draw(x, y, text, color);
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
