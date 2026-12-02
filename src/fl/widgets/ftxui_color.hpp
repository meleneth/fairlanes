#pragma once
#include <ftxui/screen/color.hpp>
#include "fl/presentation/rgb_color.hpp"

namespace fl::widgets {
[[nodiscard]] inline ftxui::Color terminal_color(fl::presentation::RgbColor color) {
  return ftxui::Color::RGB(color.red, color.green, color.blue);
}
} // namespace fl::widgets
