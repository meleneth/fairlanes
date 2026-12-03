#pragma once

#include <array>
#include "component_layout.hpp"
#include "theme.hpp"

namespace fl::mobile {

struct InspectionLayout {
  Rect title, portrait, details, equipment, close, body, up, down, feedback;
  std::array<Rect, 3> affinities;
};

constexpr InspectionLayout compose_inspection(Rect panel, bool choose_affinity) {
  const auto inner = inset(panel, theme::component_gap);
  constexpr float header = 30;
  const float footer = choose_affinity ? 44.0F : 16.0F;
  const float body_height = std::max(0.0F, inner.h - header - footer);
  const float portrait_width = std::min(114.0F, inner.w * 0.34F);
  const float body_x = inner.x + portrait_width + theme::component_gap;
  const float right = inner.x + inner.w;
  const float body_y = inner.y + header;
  const float footer_y = body_y + body_height;
  return {
      {inner.x, inner.y, inner.w - 130, header},
      {inner.x, body_y, portrait_width, body_height},
      {right - 126, inner.y, 72, 26},
      {right - 51, inner.y, 26, 26},
      {right - 22, inner.y, 22, 26},
      {body_x, body_y, std::max(0.0F, right - body_x - 26), body_height},
      {right - 22, body_y, 22, std::min(22.0F, body_height / 2)},
      {right - 22, footer_y - std::min(22.0F, body_height / 2), 22,
       std::min(22.0F, body_height / 2)},
      {inner.x, inner.y + inner.h - 16, inner.w, 16},
      arrange(Rect{inner.x, footer_y, inner.w, 24}, Axis::Horizontal,
              std::array{Track{0, 1}, Track{0, 1}, Track{0, 1}}, theme::component_gap)};
}

} // namespace fl::mobile
