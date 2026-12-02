#pragma once
#include <cstddef>
#include <string_view>
#include "tower_layout.hpp"
struct SDL_Renderer;
namespace fl::primitives { struct PartyData; }
namespace fl::mobile {
void draw_towers(SDL_Renderer*, const fl::primitives::PartyData&, std::size_t, int, std::string_view, const TowerLayout&);
}
