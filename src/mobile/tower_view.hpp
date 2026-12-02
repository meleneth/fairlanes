#pragma once
#include <cstddef>
#include <string_view>
struct SDL_Renderer;
namespace fl::primitives { struct PartyData; }
namespace fl::mobile {
void draw_towers(SDL_Renderer*, const fl::primitives::PartyData&, std::size_t, int, std::string_view);
}
