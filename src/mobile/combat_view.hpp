#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
#include "combat_composition.hpp"
struct SDL_Renderer;
namespace fl::context { struct AccountCtx; }
namespace fl::mobile {
void draw_combat(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
                 std::size_t selected, std::uint64_t elapsed_beats, bool autoplay, int overdrive, const CombatComposition& composition);
void draw_settings(SDL_Renderer* renderer, int overdrive, std::string_view update_feedback);
}
