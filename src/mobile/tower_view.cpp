#include "tower_view.hpp"
#include "widgets.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/widgets/tower_route_label.hpp"
#include <string>

namespace fl::mobile {
void draw_towers(SDL_Renderer* renderer, const fl::primitives::PartyData& party,
                 std::size_t selected, int floor, std::string_view feedback) {
  SDL_SetRenderDrawColor(renderer, 17, 26, 34, 255);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, "ORIGIN TOWERS");
  label(renderer, 8, 36, std::string(party.name()).substr(0, 42));
  static_assert(tower_slots == fl::primitives::PartyData::kOriginBiomeIds.size());
  const auto route = party.tower_route();
  for (std::size_t i = 0; i < tower_slots; ++i) {
    const auto biome = fl::primitives::PartyData::kOriginBiomeIds[i];
    const bool unlocked = party.biome_unlocked(biome);
    const auto bounds = tower_row(i);
    button(renderer, bounds, fl::widgets::tower_biome_label(biome), i == selected, unlocked);
    label(renderer, 14, bounds.y + 26, unlocked ?
        "Cleared " + std::to_string(party.highest_tower_floor_cleared(biome)) +
        " / 100 | Frontier " + std::to_string(party.latest_tower_floor(biome)) : "Locked");
    if (route && route->biome_id == biome)
      label(renderer, 250, bounds.y + 8, "Active");
  }
  const auto biome = fl::primitives::PartyData::kOriginBiomeIds[selected];
  const int latest = party.latest_tower_floor(biome);
  label(renderer, 8, 370, "Destination floor");
  button(renderer, floor_minus, "-", false, floor > 1);
  button(renderer, floor_plus, "+", false, floor < latest);
  label(renderer, 102, 413, std::to_string(floor) + " / " + std::to_string(latest));
  button(renderer, floor_first, "First floor", false, latest > 0);
  button(renderer, floor_latest, "Frontier", false, latest > 0);
  button(renderer, tower_confirm, "Select destination", false, latest > 0);
  label(renderer, 8, 560, feedback.substr(0, 43));
  button(renderer, back_button, "Back to combat");
  SDL_RenderPresent(renderer);
}
}
