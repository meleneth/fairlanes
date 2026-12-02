#include "log_view.hpp"
#include "widgets.hpp"
#include "fl/presentation/log_style.hpp"

namespace fl::mobile {
void draw_log_row(SDL_Renderer* renderer, float x, float y, const LogRow& spans) {
  std::size_t column = 0;
  for (const auto& span : spans) {
    if (column >= log_columns) break;
    const auto part = span.text.substr(0, log_columns - column);
    const auto rgb = fl::presentation::log_color(span.tag).value_or(
        fl::presentation::RgbColor{240, 240, 230});
    label(renderer, x + static_cast<float>(column) * log_glyph_width, y, part,
          {rgb.red, rgb.green, rgb.blue});
    column += part.size();
  }
}
void draw_log(SDL_Renderer* renderer, const fl::presentation::CombatLog& log,
              const LogHistory& history) {
  SDL_SetRenderDrawColor(renderer, 17, 26, 34, 255);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, "COMBAT LOG");
  label(renderer, 8, 28, history.following ? "Live / swipe down for history" : "History / tap Live to resume");
  const auto live_rows = history.following ? wrap_log(log.entries()) : std::vector<LogRow>{};
  const auto& rows = history.following ? live_rows : history.snapshot;
  const auto end = rows.size() - std::min(rows.size(), history.offset);
  const auto first = end > log_visible_rows ? end - log_visible_rows : 0;
  float y = log_body.y;
  for (std::size_t i = first; i < end; ++i) {
    draw_log_row(renderer, log_body.x, y, rows[i]);
    y += 14;
  }
  button(renderer, log_older, "Older");
  button(renderer, log_live, "Live", history.following);
  button(renderer, log_newer, "Newer", false, !history.following);
  button(renderer, back_button, "Back to combat");
  label(renderer, 8, 622, std::to_string(log.size()) + " / " + std::to_string(log.max_entries()) + " entries");
  SDL_RenderPresent(renderer);
}
}
