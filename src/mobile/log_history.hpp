#pragma once
#include <algorithm>
#include <cstddef>
#include <deque>
#include <string>
#include <vector>
#include "fl/presentation/combat_log.hpp"
#include "fl/presentation/log_markup.hpp"
#include "layout.hpp"

namespace fl::mobile {
using LogRow = std::vector<fl::presentation::LogSpan>;
inline constexpr std::size_t log_columns = 43;
inline constexpr float log_glyph_width = 8;
inline std::vector<LogRow> wrap_log(const std::deque<fl::presentation::LogEntry>& entries, std::size_t columns = log_columns) {
  columns = std::max(std::size_t{1}, columns);
  std::vector<LogRow> rows;
  for (const auto& entry : entries) {
    rows.emplace_back();
    std::size_t column = 0;
    const auto spans = entry.markup ? fl::presentation::parse_log_markup(entry.text) :
        LogRow{{entry.text, {}}};
    for (const auto& span : spans) {
      std::size_t start = 0;
      while (start < span.text.size()) {
        if (column == columns) { rows.emplace_back(); column = 0; }
        if (span.text[start] == '\n') { rows.emplace_back(); column = 0; ++start; continue; }
        const auto newline = span.text.find('\n', start);
        const auto count = std::min(columns - column,
            newline == std::string::npos ? span.text.size() - start : newline - start);
        rows.back().push_back({span.text.substr(start, count), span.tag});
        start += count;
        column += count;
      }
    }
  }
  return rows;
}
struct LogHistory {
  bool following{true};
  std::size_t offset{};
  std::vector<LogRow> snapshot;
  void live() { following = true; offset = 0; snapshot.clear(); }
  void scroll(const std::deque<fl::presentation::LogEntry>& entries, int delta) {
    if (delta == 0) return;
    if (following) {
      if (delta < 0) return;
      snapshot = wrap_log(entries);
      following = false;
    }
    const auto limit = snapshot.size() > log_visible_rows ? snapshot.size() - log_visible_rows : 0;
    if (delta > 0) offset = std::min(limit, offset + static_cast<std::size_t>(delta));
    else offset -= std::min(offset, static_cast<std::size_t>(-static_cast<long long>(delta)));
    if (offset == 0) live();
  }
};
} // namespace fl::mobile
