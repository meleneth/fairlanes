#pragma once
#include "management_layout.hpp"

namespace fl::mobile {
struct TowerLayout {
  generated::TowersRegions regions{};
  std::array<Rect, tower_slots> rows{};
  Rect minus{}, floor{}, plus{}, first{}, latest{};
};
[[nodiscard]] constexpr TowerLayout compose_towers(Rect canvas) noexcept {
  TowerLayout out;
  const auto root = inset(canvas, theme::screen_padding);
  out.regions = canvas.w > canvas.h ? generated::towers_wide(root) : generated::towers_portrait(root);
  out.rows = list_rows<tower_slots>(out.regions.biomes);
  const auto step = arrange(out.regions.floor_step, Axis::Horizontal,
      std::array{Track{0, 1}, Track{0, 2}, Track{0, 1}}, theme::component_gap);
  out.minus = step[0];
  out.floor = step[1];
  out.plus = step[2];
  const auto presets = arrange(out.regions.floor_presets, Axis::Horizontal,
      std::array{Track{0, 1}, Track{0, 1}}, theme::component_gap);
  out.first = presets[0];
  out.latest = presets[1];
  return out;
}
[[nodiscard]] constexpr std::optional<Action> towers_hit(const TowerLayout& layout, float x, float y) noexcept {
  if (layout.regions.back.contains(x, y)) return Action{ActionKind::Back};
  for (std::size_t i = 0; i < layout.rows.size(); ++i)
    if (layout.rows[i].contains(x, y)) return Action{ActionKind::ChooseTower, i};
  if (layout.minus.contains(x, y)) return Action{ActionKind::FloorMinus};
  if (layout.plus.contains(x, y)) return Action{ActionKind::FloorPlus};
  if (layout.first.contains(x, y)) return Action{ActionKind::FloorFirst};
  if (layout.latest.contains(x, y)) return Action{ActionKind::FloorLatest};
  if (layout.regions.confirm.contains(x, y)) return Action{ActionKind::ConfirmTower};
  return std::nullopt;
}
}
