#pragma once
#include <SDL3/SDL.h>
#include <cstdio>
#include "widgets.hpp"
#include "settings_layout.hpp"

namespace fl::mobile {
class ViewportDebug {
  bool enabled_{};
public:
  // A settings-only control, separate from gameplay hit testing.
  bool activate(Screen screen, float x, float y, const SettingsLayout& layout) {
    if (screen != Screen::Settings || !layout.regions.debug.contains(x, y)) return false;
    enabled_ = !enabled_;
    return true;
  }
  void draw(SDL_Renderer* renderer, Screen screen, Rect logical, const SettingsLayout& layout) const {
    if (screen == Screen::Settings)
      button(renderer, layout.regions.debug, enabled_ ? "Viewport debug ON" : "Viewport debug OFF", enabled_);
    if (!enabled_) return;
    int output_w = 0, output_h = 0, window_w = 0, window_h = 0;
    SDL_Rect viewport{}, safe{};
    float sx = 0, sy = 0;
    SDL_GetRenderOutputSize(renderer, &output_w, &output_h);
    if (auto* window = SDL_GetRenderWindow(renderer))
      SDL_GetWindowSize(window, &window_w, &window_h);
    SDL_GetRenderViewport(renderer, &viewport);
    SDL_GetRenderSafeArea(renderer, &safe);
    SDL_GetRenderScale(renderer, &sx, &sy);
    const Rect panel = screen == Screen::Settings ? layout.regions.diagnostics :
        Rect{0, logical.h - 132.0F, logical.w, 130};
    fill(renderer, panel, {0, 0, 0});
    char line[128]{};
    const auto print = [&](float offset, const char* value) {
      label(renderer, panel.x + 4, panel.y + offset, value, {255, 230, 90});
    };
    std::snprintf(line, sizeof(line), "Output %dx%d Win %dx%d", output_w, output_h, window_w, window_h);
    print(4, line);
    std::snprintf(line, sizeof(line), "Viewport %d,%d %dx%d", viewport.x, viewport.y, viewport.w, viewport.h);
    print(20, line);
    std::snprintf(line, sizeof(line), "Safe(local) %d,%d %dx%d", safe.x, safe.y, safe.w, safe.h);
    print(36, line);
    std::snprintf(line, sizeof(line), "Logical %.0fx%.0f", static_cast<double>(logical.w), static_cast<double>(logical.h));
    print(52, line);
    std::snprintf(line, sizeof(line), "Scale %.3f x %.3f", static_cast<double>(sx), static_cast<double>(sy));
    print(68, line);
    if (auto* window = SDL_GetRenderWindow(renderer)) {
      SDL_DisplayMode const* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
      if (mode) {
        std::snprintf(line, sizeof(line), "Display %dx%d", mode->w, mode->h);
        print(84, line);
      }
    }
    print(100, "Yellow = logical viewport edge");
    constexpr Color edge{255, 230, 90};
    fill(renderer, {0, 0, 2, logical.h}, edge);
    fill(renderer, {logical.w - 2, 0, 2, logical.h}, edge);
  }
};
}
