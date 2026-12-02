#pragma once
#include "management_layout.hpp"

namespace fl::mobile {
struct LogLayout {
  generated::LogRegions regions{};
  Rect older{}, live{}, newer{};
  std::size_t columns{}, visible_rows{};
};
constexpr LogLayout compose_log(Rect canvas) {
  LogLayout out;
  const auto root = inset(canvas, theme::screen_padding);
  out.regions = canvas.w > canvas.h ? generated::log_wide(root) : generated::log_portrait(root);
  const auto controls = page_regions(out.regions.controls);
  out.older = controls.previous;
  out.live = controls.label;
  out.newer = controls.next;
  out.columns = std::max(std::size_t{1}, static_cast<std::size_t>(out.regions.body.w / theme::glyph_width));
  out.visible_rows = std::max(std::size_t{1}, static_cast<std::size_t>(out.regions.body.h / theme::log_row_height));
  return out;
}
constexpr std::optional<Action> log_hit(const LogLayout& layout, float x, float y) {
  if (layout.regions.back.contains(x, y)) return Action{ActionKind::Back};
  if (layout.older.contains(x, y)) return Action{ActionKind::LogOlder};
  if (layout.live.contains(x, y)) return Action{ActionKind::LogLive};
  if (layout.newer.contains(x, y)) return Action{ActionKind::LogNewer};
  return std::nullopt;
}
}
