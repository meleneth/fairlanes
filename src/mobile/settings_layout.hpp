#pragma once
#include "theme.hpp"
#include "mobile/generated/combat_layout.hpp"

namespace fl::mobile {
inline constexpr std::size_t speed_count =
    static_cast<std::size_t>(fl::primitives::WorldClock::kMaxBeatRateMultiplier);
struct SettingsLayout {
  generated::SettingsRegions regions{};
  std::array<Rect, speed_count> speeds{};
};
[[nodiscard]] constexpr SettingsLayout compose_settings(Rect canvas) noexcept {
  SettingsLayout out;
  const auto root = inset(canvas, theme::screen_padding);
  out.regions = canvas.w > canvas.h ? generated::settings_wide(root) : generated::settings_portrait(root);
  constexpr std::size_t columns = 4;
  constexpr std::size_t rows = (speed_count + columns - 1) / columns;
  std::array<Track, rows> row_tracks{};
  std::array<Track, columns> column_tracks{};
  for (auto& track : row_tracks) track.flex = 1;
  for (auto& track : column_tracks) track.flex = 1;
  const auto bands = arrange(out.regions.speeds, Axis::Vertical, row_tracks, theme::component_gap);
  for (std::size_t r = 0; r < rows; ++r) {
    const auto cells = arrange(bands[r], Axis::Horizontal, column_tracks, theme::component_gap);
    for (std::size_t c = 0; c < columns && r * columns + c < speed_count; ++c)
      out.speeds[r * columns + c] = cells[c];
  }
  return out;
}
[[nodiscard]] constexpr std::optional<Action> settings_hit(const SettingsLayout& layout, float x, float y) noexcept {
  if (layout.regions.back.contains(x, y)) return Action{ActionKind::Back};
  if (layout.regions.update.contains(x, y)) return Action{ActionKind::UpdateApk};
  for (std::size_t i = 0; i < layout.speeds.size(); ++i)
    if (layout.speeds[i].contains(x, y)) return Action{ActionKind::SetOverdrive, i + 1};
  return std::nullopt;
}
}
