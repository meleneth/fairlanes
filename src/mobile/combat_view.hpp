#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include "combat_composition.hpp"
struct SDL_Renderer;
namespace fl::context { struct AccountReadCtx; }
namespace fl::mobile {
void draw_combat(SDL_Renderer* renderer, const fl::context::AccountReadCtx& account,
                 std::size_t selected, std::uint64_t elapsed_beats, bool autoplay, int overdrive, const CombatComposition& composition,
                 bool show_log = true);
}
