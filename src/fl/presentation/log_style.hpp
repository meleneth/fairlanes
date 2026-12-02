#pragma once
#include <array>
#include <charconv>
#include <optional>
#include <string_view>
#include <utility>
#include "fl/presentation/palette.hpp"

namespace fl::presentation {
inline constexpr std::array log_palette_tags{
    std::pair<std::string_view, std::size_t>{"player_name", 22},
    std::pair<std::string_view, std::size_t>{"cloth_player_name", 29},
    std::pair<std::string_view, std::size_t>{"leather_player_name", 15},
    std::pair<std::string_view, std::size_t>{"plate_player_name", 36},
    std::pair<std::string_view, std::size_t>{"enemy_name", 34},
    std::pair<std::string_view, std::size_t>{"xp", 29},
    std::pair<std::string_view, std::size_t>{"level", 15},
    std::pair<std::string_view, std::size_t>{"error", 4},
    std::pair<std::string_view, std::size_t>{"warn", 6},
    std::pair<std::string_view, std::size_t>{"ability", 21},
    std::pair<std::string_view, std::size_t>{"ok", 19},
    std::pair<std::string_view, std::size_t>{"orange", 8},
    std::pair<std::string_view, std::size_t>{"green", 21},
    std::pair<std::string_view, std::size_t>{"blue", 29},
    std::pair<std::string_view, std::size_t>{"yellow", 15},
    std::pair<std::string_view, std::size_t>{"red", 37},
    std::pair<std::string_view, std::size_t>{"bravo", 29},
    std::pair<std::string_view, std::size_t>{"black", 0}
};
inline std::optional<RgbColor> log_color(std::string_view tag) {
  for (const auto& [name, index] : log_palette_tags)
    if (tag == name) return color_at(index);
  if (tag == "hint") return RgbColor{148, 148, 148};
  constexpr std::string_view prefix = "palette_";
  if (!tag.starts_with(prefix)) return std::nullopt;
  tag.remove_prefix(prefix.size());
  if (tag.empty()) return std::nullopt;
  std::size_t index{};
  const auto [end, error] = std::from_chars(tag.data(), tag.data() + tag.size(), index);
  if (error != std::errc{} || end != tag.data() + tag.size() || index >= palette.size())
    return std::nullopt;
  return color_at(index);
}
} // namespace fl::presentation
