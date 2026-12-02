#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <chrono>
#include <cstdint>
#include <exception>
#include <optional>
#include <string>

#include "fl/context.hpp"
#include "fl/grand_central.hpp"

#include "layout.hpp"
#include "combat_view.hpp"
#include "character_view.hpp"
#include "viewport.hpp"

namespace {
using namespace fl::mobile;
int run(SDL_Renderer* renderer) {
  fl::GrandCentral game{1, 1, 0, true, true, std::nullopt, true, true};
  game.innervate_event_system();
  const auto account = game.account_context(0);
  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  double pending = 0;
  bool running = true;
  bool paused = false;
  std::size_t selected = 0;
  Screen screen = Screen::Combat;
  entt::entity inspected = entt::null;
  const auto activate = [&](float x, float y) {
    const auto& parties = account.account_data().parties();
    const auto members = selected < parties.size() ? parties[selected].members().size() : 0;
    const auto action = hit_test(x, y, parties.size(), members, screen);
    if (!action) return;
    switch (action->kind) {
    case ActionKind::SelectParty: selected = action->party; break;
    case ActionKind::InspectCharacter:
      inspected = parties[selected].members()[action->party].member_id();
      screen = Screen::Character;
      break;
    case ActionKind::Back:
      screen = Screen::Combat;
      inspected = entt::null;
      break;
    case ActionKind::ToggleAutoplay:
      if (auto* objectives = game.objectives())
        objectives->request_autoplay(!objectives->autoplay_enabled());
      break;
    }
  };
  while (running) {
    bool canvas_ready = configure_canvas(renderer);
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT: running = false; break;
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
        canvas_ready = configure_canvas(renderer); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: paused = true; pending = 0; break;
      case SDL_EVENT_DID_ENTER_FOREGROUND: paused = false; previous = Clock::now(); break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (canvas_ready && !paused && event.button.button == SDL_BUTTON_LEFT &&
            event.button.which != SDL_TOUCH_MOUSEID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event))
          activate(event.button.x, event.button.y);
        break;
      case SDL_EVENT_FINGER_DOWN:
        if (canvas_ready && !paused && event.tfinger.touchID != SDL_MOUSE_TOUCHID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event))
          activate(event.tfinger.x, event.tfinger.y);
        break;
      default: break;
      }
    }
    if (!running) break;
    const auto now = Clock::now();
    if (!paused) {
      pending += std::chrono::duration<double>(now - previous).count();
      const double interval = 1.0 / game.world_clock().effective_beats_per_wall_second();
      // Bound work per frame, retaining unprocessed simulation time.
      for (int i = 0; i < 32 && pending >= interval; ++i) {
        game.advance_beat();
        pending -= interval;
      }
      game.resolve_visuals_for_render();
      if (canvas_ready) {
        const auto& parties = account.account_data().parties();
        if (screen == Screen::Character &&
            (selected >= parties.size() || !account.reg().valid(inspected) ||
             !parties[selected].members().contains(inspected))) {
          screen = Screen::Combat;
          inspected = entt::null;
        }
        if (screen == Screen::Character)
          draw_character(renderer, account, inspected);
        else
          draw_combat(renderer, account, selected, game.world_clock().elapsed_beats(),
                      game.objectives() && game.objectives()->autoplay_enabled());
      }
    }
    previous = now;
    SDL_Delay(paused ? 50 : 8);
  }
  return 0;
}
} // namespace

int main(int, char**) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL_Init: %s", SDL_GetError());
    return 1;
  }
  SDL_Window* window = nullptr;
  SDL_Renderer* renderer = nullptr;
  if (!SDL_CreateWindowAndRenderer("Fairlanes", width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                   &window, &renderer)) {
    SDL_Log("Create window: %s", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  int status = 1;
  try { status = run(renderer); }
  catch (const std::exception& error) { SDL_Log("Fairlanes: %s", error.what()); }
  catch (...) { SDL_Log("Fairlanes: unknown exception"); }
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return status;
}
