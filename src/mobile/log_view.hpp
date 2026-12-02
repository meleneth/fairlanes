#pragma once
#include "log_history.hpp"
struct SDL_Renderer;
namespace fl::mobile {
void draw_log_row(SDL_Renderer*, float, float, const LogRow&);
void draw_log(SDL_Renderer*, const fl::presentation::CombatLog&, const LogHistory&);
}
