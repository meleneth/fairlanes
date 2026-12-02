#include "fl/lospec500.hpp"
#include "fl/presentation/palette.hpp"
#include "fl/widgets/ftxui_color.hpp"

#include <array>
#include <cstdint>
#include <stdexcept>

namespace fl::lospec500 {

std::span<const ftxui::Color> raw_colors() {
  static const auto palette = [] {
    std::array<ftxui::Color, fl::presentation::palette.size()> result{};
    for (std::size_t i = 0; i < result.size(); ++i) {
      result[i] = fl::widgets::terminal_color(fl::presentation::palette[i]);
    }
    return result;
  }();

  return palette;
}

ftxui::Color color_at(std::size_t i) {
  auto palette = raw_colors();

  if (i >= palette.size()) {
    throw std::out_of_range("lospec500 palette index");
  }

  return palette[i];
}

ftxui::Decorator on_not_black(ftxui::Color color) {
  return ftxui::color(color) | ftxui::bgcolor(color_at(0));
}

std::span<const ftxui::Decorator> colors() {
  static const auto palette = [] {
    std::array<ftxui::Decorator, fl::presentation::palette.size()> out{};

    auto raw = raw_colors();
    for (std::size_t i = 0; i < raw.size(); ++i) {
      out[i] = fl::lospec500::on_not_black(raw[i]);
    }

    return out;
  }();

  return palette;
}

ftxui::Decorator at(std::size_t i) {
  auto palette = colors();

  if (i >= palette.size()) {
    throw std::out_of_range("lospec500 palette index");
  }

  return palette[i];
}

} // namespace fl::lospec500
