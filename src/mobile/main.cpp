#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <entt/entity/registry.hpp>
#include <exception>
#include <optional>
#include <string>

#include "fl/context.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/atb_charge.hpp"
#include "fl/ecs/components/combat_resources.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/presentation/log_markup.hpp"
#include "fl/grand_central.hpp"

namespace {
constexpr int width = 360;
constexpr int height = 640;
constexpr float tab_width = 72.0F;

void color(SDL_Renderer* renderer, Uint8 r, Uint8 g, Uint8 b) {
  SDL_SetRenderDrawColor(renderer, r, g, b, 255);
}
void rect(SDL_Renderer* renderer, float x, float y, float w, float h) {
  const SDL_FRect area{x, y, w, h};
  SDL_RenderFillRect(renderer, &area);
}
void label(SDL_Renderer* renderer, float x, float y, const std::string& text) {
  color(renderer, 240, 240, 230);
  SDL_RenderDebugText(renderer, x, y, text.c_str());
}
void combatant(SDL_Renderer* renderer, entt::registry& registry,
               entt::entity entity, float x, float y, bool hostile) {
  if (!registry.valid(entity)) return;
  const auto* stats = registry.try_get<fl::ecs::components::Stats>(entity);
  if (!stats) return;
  const int max_hp = fl::ecs::systems::effective_combat_stats(registry, entity).max_hp;
  color(renderer, 30, 43, 55);
  rect(renderer, x, y, 164, 53);
  if (hostile) color(renderer, 173, 91, 78);
  else color(renderer, 83, 155, 122);
  rect(renderer, x + 5, y + 5, 24, 24);
  label(renderer, x + 34, y + 6, stats->name_.substr(0, 15));
  label(renderer, x + 34, y + 20,
        std::to_string(stats->hp_) + "/" + std::to_string(max_hp));
  color(renderer, 55, 65, 67);
  rect(renderer, x + 5, y + 39, 154, 6);
  const auto ratio = std::clamp(static_cast<float>(stats->hp_) /
      static_cast<float>(std::max(1, max_hp)), 0.0F, 1.0F);
  color(renderer, 112, 190, 117);
  rect(renderer, x + 5, y + 39, 154 * ratio, 6);
  if (const auto* atb = registry.try_get<fl::ecs::components::AtbCharge>(entity)) {
    const float charge = atb->max_charge > 0 ? std::clamp(static_cast<float>(atb->charge) /
        static_cast<float>(atb->max_charge), 0.0F, 1.0F) : 0.0F;
    color(renderer, 55, 65, 67);
    rect(renderer, x + 5, y + 47, 154, 3);
    color(renderer, 100, 175, 230);
    rect(renderer, x + 5, y + 47, 154 * charge, 3);
  }
  if (const auto* resources = registry.try_get<fl::ecs::components::CombatResources>(entity)) {
    const auto& adrenaline = resources->get(fl::resources::CombatResource::Adrenaline);
    const auto& reflexes = resources->get(fl::resources::CombatResource::Reflexes);
    label(renderer, x + 5, y + 30, "A:" + std::to_string(adrenaline.current) +
          " R:" + std::to_string(reflexes.current));
  }
}
void draw(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
          std::size_t selected, std::uint64_t elapsed_beats, bool autoplay) {
  color(renderer, 17, 26, 34);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, "FAIRLANES / MOBILE");
  const auto& parties = account.account_data().parties();
  for (std::size_t i = 0; i < 5; ++i) {
    const float x = static_cast<float>(i) * tab_width;
    if (i == selected) color(renderer, 62, 104, 84);
    else color(renderer, 40, 52, 65);
    rect(renderer, x + 2, 33, tab_width - 4, 38);
    label(renderer, x + 8, 41, "Party " + std::to_string(i + 1));
    label(renderer, x + 8, 54, i < parties.size() ? "Open" : "Locked");
  }
  if (selected >= parties.size()) {
    label(renderer, 8, 86, "No available party");
    SDL_RenderPresent(renderer);
    return;
  }
  const auto& party = parties.at(selected);
  label(renderer, 8, 86, std::string(party.name()));
  if (const auto route = party.tower_route()) {
    label(renderer, 8, 103, std::string(route->biome_id));
    label(renderer, 8, 117, "Floor " + std::to_string(route->floor));
  }
  label(renderer, 8, 137, party.in_combat() ? "In combat" : "Between encounters");
  label(renderer, 8, 160, "HEROES");
  label(renderer, 188, 160, "ENEMIES");
  float y = 178;
  for (const auto& member : party.members()) {
    if (y + 53 > 480) break;
    combatant(renderer, account.reg(), member.member_id(), 8, y, false);
    y += 59;
  }
  if (party.has_encounter()) {
    y = 178;
    for (const auto entity : party.encounter_data().defenders().members()) {
      if (y + 53 > 480) break;
      combatant(renderer, account.reg(), entity, 188, y, true);
      y += 59;
    }
  }
  label(renderer, 8, 480, "COMBAT LOG");
  const auto& entries = party.log().entries();
  const auto first = entries.size() > 6 ? entries.size() - 6 : 0;
  float log_y = 494;
  for (std::size_t i = first; i < entries.size(); ++i) {
    std::string line;
    if (entries[i].markup) {
      for (const auto& span : fl::presentation::parse_log_markup(entries[i].text))
        line += span.text;
    } else {
      line = entries[i].text;
    }
    label(renderer, 8, log_y, line.substr(0, 43));
    log_y += 12;
  }
  color(renderer, 40, 70, 85);
  rect(renderer, 8, 574, 344, 40);
  label(renderer, 16, 586, autoplay ? "Autoplay ON (tap to disable)" : "Autoplay OFF (tap to enable)");
  label(renderer, 8, 622, "World beat: " + std::to_string(elapsed_beats));
  SDL_RenderPresent(renderer);
}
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
  while (running) {
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT: running = false; break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: paused = true; pending = 0; break;
      case SDL_EVENT_DID_ENTER_FOREGROUND: paused = false; previous = Clock::now(); break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        if (paused || event.button.button != SDL_BUTTON_LEFT) break;
        float x = 0, y = 0;
        if (SDL_RenderCoordinatesFromWindow(renderer, event.button.x, event.button.y, &x, &y)
            && x >= 0 && x < width) {
          if (y >= 33 && y < 71) {
            const auto index = static_cast<std::size_t>(x / tab_width);
            if (index < account.account_data().parties().size()) selected = index;
          } else if (y >= 574 && y < 614 && x >= 8 && x < 352) {
            if (auto* objectives = game.objectives())
              objectives->request_autoplay(!objectives->autoplay_enabled());
          }
        }
        break;
      }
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
      draw(renderer, account, selected, game.world_clock().elapsed_beats(),
           game.objectives() && game.objectives()->autoplay_enabled());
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
  SDL_SetRenderLogicalPresentation(renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
  int status = 1;
  try { status = run(renderer); }
  catch (const std::exception& error) { SDL_Log("Fairlanes: %s", error.what()); }
  catch (...) { SDL_Log("Fairlanes: unknown exception"); }
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return status;
}
