#include "log_view.hpp"
#include "widgets.hpp"
#include "component_layout.hpp"
#include "fl/presentation/log_style.hpp"

namespace fl::mobile {
void draw_log_row(SDL_Renderer* renderer, float x, float y, const LogRow& spans, std::size_t columns) {
  std::size_t column = 0;
  for (const auto& span : spans) {
    if (column >= columns) break;
    const auto part = span.text.substr(0, columns - column);
    const auto rgb = fl::presentation::log_color(span.tag).value_or(
        fl::presentation::RgbColor{theme::text.r, theme::text.g, theme::text.b});
    label(renderer, x + static_cast<float>(column) * log_glyph_width, y, part,
          {rgb.red, rgb.green, rgb.blue});
    column += part.size();
  }
}
void draw_log_panel(SDL_Renderer* renderer, Rect bounds, const fl::presentation::CombatLog& log) {
  if (bounds.w < 16 || bounds.h < 28) return;
  fill(renderer, bounds, theme::log_panel);
  const auto inner = inset(bounds, 4);
  const auto columns = static_cast<std::size_t>(inner.w / log_glyph_width);
  const auto capacity = static_cast<std::size_t>(std::max(0.0F, inner.h - theme::log_row_height) / theme::preview_row_height);
  label(renderer, inner.x, inner.y, std::string("COMBAT LOG (tap)").substr(0, columns));
  // Work backwards through only enough entries to fill the viewport.
  std::deque<fl::presentation::LogEntry> recent;
  const auto& entries = log.entries();
  const auto count = std::min(capacity, entries.size());
  recent.insert(recent.end(), entries.end() - static_cast<std::ptrdiff_t>(count), entries.end());
  const auto rows = wrap_log(recent, columns);
  const auto first = rows.size() > capacity ? rows.size() - capacity : 0;
  float y = inner.y + theme::log_row_height;
  for (std::size_t i = first; i < rows.size(); ++i) {
    draw_log_row(renderer, inner.x, y, rows[i], columns);
    y += theme::preview_row_height;
  }
}
void draw_log(SDL_Renderer* renderer, const fl::presentation::CombatLog& log,
              const LogHistory& history) {
  clear_background(renderer);
  label(renderer, 8, 12, "COMBAT LOG");
  label(renderer, 8, 28, history.following() ? "Live / swipe down for history" : "History / tap Live to resume");
  const auto live_rows = history.following() ? wrap_log(log.entries()) : std::vector<LogRow>{};
  const auto& rows = history.following() ? live_rows : history.snapshot();
  const auto end = rows.size() - std::min(rows.size(), history.offset());
  const auto first = end > log_visible_rows ? end - log_visible_rows : 0;
  float y = log_body.y;
  for (std::size_t i = first; i < end; ++i) {
    draw_log_row(renderer, log_body.x, y, rows[i]);
    y += theme::log_row_height;
  }
  button(renderer, log_older, "Older");
  button(renderer, log_live, "Live", history.following());
  button(renderer, log_newer, "Newer", false, !history.following());
  button(renderer, back_button, "Back to combat");
  label(renderer, 8, 622, std::to_string(log.size()) + " / " + std::to_string(log.max_entries()) + " entries");
  
}
}
