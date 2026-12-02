#include "tower_view.hpp"
#include "widgets.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/widgets/tower_route_label.hpp"
#include <string>

namespace fl::mobile {
void draw_towers(SDL_Renderer* renderer, const fl::primitives::PartyData& party,
                 std::size_t selected, int floor, std::string_view feedback, const TowerLayout& layout) {
  const auto& r = layout.regions;
  clear_background(renderer);
  label(renderer, r.summary.x, r.summary.y, "ORIGIN TOWERS");
  label(renderer, r.summary.x, r.summary.y + theme::heading_height, std::string(party.name()).substr(0, 42));
  static_assert(tower_slots == fl::primitives::PartyData::kOriginBiomeIds.size());
  const auto route = party.tower_route();
  for (std::size_t i = 0; i < tower_slots; ++i) {
    const auto biome = fl::primitives::PartyData::kOriginBiomeIds[i];
    const bool unlocked = party.biome_unlocked(biome);
    const auto bounds = layout.rows[i];
    button(renderer, bounds, fl::widgets::tower_biome_label(biome), i == selected, unlocked);
    label(renderer, bounds.x + theme::button_text_x, bounds.y + 26, unlocked ?
        "Cleared " + std::to_string(party.highest_tower_floor_cleared(biome)) +
        " / 100 | Frontier " + std::to_string(party.latest_tower_floor(biome)) : "Locked");
    if (route && route->biome_id == biome)
      label(renderer, bounds.x + bounds.w - 8 * theme::glyph_width, bounds.y + theme::button_text_y, "Active");
  }
  const auto biome = fl::primitives::PartyData::kOriginBiomeIds[selected];
  const int latest = party.latest_tower_floor(biome);
  label(renderer, r.destination.x, r.destination.y, "Destination floor");
  button(renderer, layout.minus, "-", false, floor > 1);
  button(renderer, layout.plus, "+", false, floor < latest);
  label(renderer, layout.floor.x + theme::button_text_x, layout.floor.y + theme::button_text_y, std::to_string(floor) + " / " + std::to_string(latest));
  button(renderer, layout.first, "First floor", false, latest > 0);
  button(renderer, layout.latest, "Frontier", false, latest > 0);
  button(renderer, r.confirm, "Select destination", false, latest > 0);
  label(renderer, r.feedback.x, r.feedback.y, feedback.substr(0, 43));
  button(renderer, r.back, "Back to combat");
  
}
}
