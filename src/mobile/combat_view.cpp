#include "combat_view.hpp"
#include "layout.hpp"
#include "widgets.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include "combat_roster.hpp"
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
void rect(SDL_Renderer* renderer, float x, float y, float w, float h) {
  const SDL_FRect area{x, y, w, h};
  SDL_RenderFillRect(renderer, &area);
}
void draw_settings_gear(SDL_Renderer* renderer) {
  fill(renderer, settings_button, {40, 70, 85});
  const float cx = settings_button.x + settings_button.w / 2;
  const float cy = settings_button.y + settings_button.h / 2;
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
  const auto ratio = std::clamp(static_cast<float>(stats->hp_) /
      static_cast<float>(std::max(1, max_hp)), 0.0F, 1.0F);
  meter(renderer, {x + 5, y + 39, 154, 6}, ratio, {112, 190, 117});
  if (const auto* atb = registry.try_get<fl::ecs::components::AtbCharge>(entity)) {
    const float charge = atb->max_charge > 0 ? std::clamp(static_cast<float>(atb->charge) /
        static_cast<float>(atb->max_charge), 0.0F, 1.0F) : 0.0F;
    meter(renderer, {x + 5, y + 47, 154, 3}, charge, {100, 175, 230});
  }
  if (const auto* resources = registry.try_get<fl::ecs::components::CombatResources>(entity)) {
    const auto& adrenaline = resources->get(fl::resources::CombatResource::Adrenaline);
    const auto& reflexes = resources->get(fl::resources::CombatResource::Reflexes);
    label(renderer, x + 5, y + 30, "A:" + std::to_string(adrenaline.current) +
          " R:" + std::to_string(reflexes.current));
  }
}
} // namespace
void draw_combat(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
          std::size_t selected, std::uint64_t elapsed_beats, bool autoplay, int overdrive) {
  color(renderer, 17, 26, 34);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, "FAIRLANES / MOBILE");
  draw_settings_gear(renderer);
  const auto& parties = account.account_data().parties();
  for (std::size_t i = 0; i < party_slots; ++i) {
    const float x = static_cast<float>(i) * tab_width;
    button(renderer, party_tab(i), "Party " + std::to_string(i + 1), i == selected, i < parties.size());
    label(renderer, x + 8, 54, i < parties.size() ? "Open" : "Locked");
  }
  if (selected >= parties.size()) {
    label(renderer, 8, 86, "No available party");
    SDL_RenderPresent(renderer);
    return;
  }
  button(renderer, village_button, "Village");
  const auto& party = parties.at(selected);
  label(renderer, 8, 86, std::string(party.name()));
  if (const auto route = party.tower_route()) {
    label(renderer, 8, 103, std::string(fl::widgets::tower_biome_label(route->biome_id)));
    label(renderer, 8, 117, "Floor " + std::to_string(route->floor));
  }
  label(renderer, 8, 137, party.in_combat() ? "In combat" : "Between encounters");
  button(renderer, towers_button, "Towers");
  label(renderer, 8, 160, "HEROES (tap)");
  label(renderer, 188, 160, "ENEMIES");
  std::size_t index = 0;
  for (const auto& member : party.members()) {
    if (index >= member_slots) break;
    const auto bounds = hero_card(index++);
    combatant(renderer, account.reg(), member.member_id(), bounds.x, bounds.y, false);
  }
  float y = 178;
  if (party.has_encounter()) {
    y = 178;
    for (const auto entity : hostile_combatants(party.encounter_data())) {
      if (y + 53 > 480) break;
      combatant(renderer, account.reg(), entity, 188, y, true);
      y += 59;
    }
  }
  label(renderer, 8, 480, "COMBAT LOG (tap to expand)");
  const auto& entries = party.log().entries();
  const auto first = entries.size() > 6 ? entries.size() - 6 : 0;
  float log_y = 494;
  for (std::size_t i = first; i < entries.size(); ++i) {
    const auto spans = entries[i].markup ? fl::presentation::parse_log_markup(entries[i].text) :
        LogRow{{entries[i].text, {}}};
    draw_log_row(renderer, 8, log_y, spans);
    log_y += 12;
  }
  button(renderer, autoplay_button, autoplay ? "Autoplay ON (tap to disable)" : "Autoplay OFF (tap to enable)", autoplay);
  label(renderer, 8, 622, "World beat: " + std::to_string(elapsed_beats) + " / " + std::to_string(overdrive) + "x");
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
