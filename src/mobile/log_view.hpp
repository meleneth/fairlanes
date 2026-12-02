#pragma once
#include "log_history.hpp"
#include "log_layout.hpp"
struct SDL_Renderer;
namespace fl::mobile {
void draw_log_row(SDL_Renderer*, float, float, const LogRow&, std::size_t columns = log_columns);
void draw_log_panel(SDL_Renderer*, Rect, const fl::presentation::CombatLog&);
void draw_log(SDL_Renderer*, const fl::presentation::CombatLog&, const LogHistory&, const LogLayout&);
}
