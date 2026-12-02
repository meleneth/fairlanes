#include "combat_view.hpp"
#include "layout.hpp"
#include "widgets.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include "combat_roster.hpp"
#include "combatant_card.hpp"
#include <string>
#include <entt/entity/registry.hpp>
#include "fl/context.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/atb_charge.hpp"
#include "fl/ecs/components/combat_resources.hpp"
#include "fl/ecs/systems/effective_combat_stats.hpp"
#include "fl/presentation/log_markup.hpp"
#include "log_view.hpp"
#include "fl/widgets/tower_route_label.hpp"

namespace fl::mobile {
namespace {
void color(SDL_Renderer* renderer, Uint8 r, Uint8 g, Uint8 b) {
  SDL_SetRenderDrawColor(renderer, r, g, b, 255);
}
void draw_settings_gear(SDL_Renderer* renderer, Rect bounds) {
  fill(renderer, bounds, {40, 70, 85});
  const float cx = bounds.x + bounds.w / 2;
  const float cy = bounds.y + bounds.h / 2;
  constexpr std::array<std::array<float, 2>, 8> directions{{
      {{1, 0}}, {{0.707F, 0.707F}}, {{0, 1}}, {{-0.707F, 0.707F}},
      {{-1, 0}}, {{-0.707F, -0.707F}}, {{0, -1}}, {{0.707F, -0.707F}}}};
  for (const auto& d : directions) {
    fill(renderer, {cx + d[0] * 12 - 3, cy + d[1] * 12 - 3, 6, 6}, {220, 230, 235});
  }
  fill(renderer, {cx - 10, cy - 10, 20, 20}, {220, 230, 235});
  fill(renderer, {cx - 5, cy - 5, 10, 10}, {40, 70, 85});
}
void combatant(SDL_Renderer* renderer, entt::registry& registry,
               entt::entity entity, Rect bounds, bool hostile) {
  if (!registry.valid(entity)) return;
  const auto* stats = registry.try_get<fl::ecs::components::Stats>(entity);
  if (!stats) return;
  CombatantModel model{stats->name_, stats->hp_,
      fl::ecs::systems::effective_combat_stats(registry, entity).max_hp, std::nullopt, {}, hostile};
  if (const auto* atb = registry.try_get<fl::ecs::components::AtbCharge>(entity))
    model.atb = atb->max_charge > 0 ? static_cast<float>(atb->charge) /
        static_cast<float>(atb->max_charge) : 0.0F;
  if (const auto* resources = registry.try_get<fl::ecs::components::CombatResources>(entity)) {
    const auto& adrenaline = resources->get(fl::resources::CombatResource::Adrenaline);
    const auto& reflexes = resources->get(fl::resources::CombatResource::Reflexes);
    model.resources = "A:" + std::to_string(adrenaline.current) +
                      " R:" + std::to_string(reflexes.current);
  }
  draw_combatant_card(renderer, bounds, model);
}
} // namespace
void draw_combat(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
          std::size_t selected, std::uint64_t elapsed_beats, bool autoplay, int overdrive, const CombatComposition& c) {
  color(renderer, 17, 26, 34);
  SDL_RenderClear(renderer);
  label(renderer, c.title.x, c.title.y + 10, "FAIRLANES");
  draw_settings_gear(renderer, c.settings);
  const auto& parties = account.account_data().parties();
  for (std::size_t i = 0; i < party_slots; ++i)
    button(renderer, c.tabs[i], "Party " + std::to_string(i + 1), i == selected, i < parties.size());
  if (selected >= parties.size()) {
    label(renderer, c.status.x, c.status.y, "No available party");
    SDL_RenderPresent(renderer);
    return;
  }
  button(renderer, c.village, "Village");
  button(renderer, c.towers, "Towers");
  const auto& party = parties.at(selected);
  label(renderer, c.status.x, c.status.y, std::string(party.name()).substr(0, 25));
  if (const auto route = party.tower_route()) {
    label(renderer, c.status.x, c.status.y + 14,
          std::string(fl::widgets::tower_biome_label(route->biome_id)) + " / " + std::to_string(route->floor));
  }
  label(renderer, c.status.x, c.status.y + 28, party.in_combat() ? "In combat" : "Between encounters");
  label(renderer, c.heroes_heading.x, c.heroes_heading.y, "HEROES (tap)");
  label(renderer, c.enemies_heading.x, c.enemies_heading.y, "ENEMIES");
  std::size_t index = 0;
  for (const auto& member : party.members()) {
    if (index >= c.heroes.size()) break;
    combatant(renderer, account.reg(), member.member_id(), c.heroes[index++], false);
  }
  index = 0;
  if (party.has_encounter()) {
    for (const auto entity : hostile_combatants(party.encounter_data())) {
      if (index >= c.enemies.size()) break;
      combatant(renderer, account.reg(), entity, c.enemies[index++], true);
    }
  }
  draw_log_panel(renderer, c.log, party.log());
  button(renderer, c.autoplay, autoplay ? "Autoplay ON" : "Autoplay OFF", autoplay);
  label(renderer, c.footer.x, c.footer.y,
        "World beat: " + std::to_string(elapsed_beats) + " / " + std::to_string(overdrive) + "x");
  SDL_RenderPresent(renderer);
}
void draw_settings(SDL_Renderer* renderer, int overdrive) {
  color(renderer, 17, 26, 34);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, "SETTINGS");
  label(renderer, 8, 48, "OVERDRIVE");
  label(renderer, 8, 66, "Simulation speed: " + std::to_string(overdrive) + "x");
  for (int speed = 1; speed <= fl::primitives::WorldClock::kMaxBeatRateMultiplier; ++speed)
    button(renderer, speed_button(static_cast<std::size_t>(speed - 1)),
           std::to_string(speed) + "x", speed == overdrive);
  label(renderer, 8, 246, "Changes world speed, not combat rules.");
  button(renderer, back_button, "Back to combat");
  SDL_RenderPresent(renderer);
}
} // namespace fl::mobile
