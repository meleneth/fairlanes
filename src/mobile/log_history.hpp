#pragma once
#include <algorithm>
#include <cstddef>
#include <deque>
#include <string>
#include <vector>
#include <boost/sml.hpp>
#include "fl/presentation/combat_log.hpp"
#include "fl/presentation/log_markup.hpp"
#include "layout.hpp"
#include "theme.hpp"

namespace fl::mobile {
using LogRow = std::vector<fl::presentation::LogSpan>;
inline constexpr std::size_t log_columns = 43;
inline constexpr float log_glyph_width = theme::glyph_width;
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
namespace log_interaction {
namespace sml = boost::sml;
struct Following {};
struct Browsing {};
struct Scroll { const std::deque<fl::presentation::LogEntry>& entries; int delta; std::size_t columns; std::size_t visible; };
struct Live {};
struct Resize { std::size_t columns; std::size_t visible; };
struct Data {
  std::size_t offset{};
  std::vector<LogRow> snapshot;
  std::deque<fl::presentation::LogEntry> entries;
  std::size_t columns{log_columns};
  std::size_t visible{log_visible_rows};
};
struct Table {
  auto operator()() const {
    using namespace sml;
    const auto can_browse = [](const Scroll& e) {
      return e.delta > 0 && wrap_log(e.entries, e.columns).size() > e.visible;
    };
    const auto begin = [](const Scroll& e, Data& d) {
      d.entries = e.entries;
      d.columns = e.columns;
      d.visible = e.visible;
      d.snapshot = wrap_log(d.entries, d.columns);
      d.offset = std::min(d.snapshot.size()-d.visible, static_cast<std::size_t>(e.delta));
    };
    const auto reaches_live = [](const Scroll& e, const Data& d) {
      return e.delta < 0 && static_cast<std::size_t>(-static_cast<long long>(e.delta)) >= d.offset;
    };
    const auto move = [](const Scroll& e, Data& d) {
      if (e.delta > 0) d.offset += std::min(d.snapshot.size()-std::min(d.snapshot.size(),d.visible)-d.offset,
                                           static_cast<std::size_t>(e.delta));
      else if (e.delta < 0) d.offset -= static_cast<std::size_t>(-static_cast<long long>(e.delta));
    };
    const auto resize = [](const Resize& e, Data& d) {
      if (e.columns == d.columns && e.visible == d.visible) return;
      // Keep the same frozen entries; map the bottom row by its text position.
      if (e.columns != d.columns) {
        const auto old_end = d.snapshot.size() - std::min(d.snapshot.size(), d.offset);
        std::size_t entry_index = 0;
        std::size_t remaining = old_end;
        std::size_t characters = 0;
        for (const auto& entry : d.entries) {
          const auto rows = wrap_log(std::deque<fl::presentation::LogEntry>{entry}, d.columns);
          if (remaining <= rows.size()) {
            for (std::size_t i = 0; i < remaining; ++i)
              for (const auto& span : rows[i]) characters += span.text.size();
            break;
          }
          remaining -= rows.size();
          ++entry_index;
        }
        d.snapshot = wrap_log(d.entries, e.columns);
        std::size_t end = 0;
        for (std::size_t i = 0; i < d.entries.size() && i <= entry_index; ++i) {
          const auto rows = wrap_log(std::deque<fl::presentation::LogEntry>{d.entries[i]}, e.columns);
          if (i < entry_index) { end += rows.size(); continue; }
          std::size_t consumed = 0;
          for (const auto& row : rows) {
            ++end;
            for (const auto& span : row) consumed += span.text.size();
            if (consumed >= characters) break;
          }
        }
        d.offset = d.snapshot.size() - std::min(d.snapshot.size(), end);
      }
      d.columns = e.columns;
      d.visible = e.visible;
      d.offset = std::min(d.offset, d.snapshot.size() - std::min(d.snapshot.size(), d.visible));
    };
    const auto clear = [](Data& d) { d.offset=0; d.snapshot.clear(); d.entries.clear(); };
    return make_transition_table(
      *state<Following> + event<Scroll>[can_browse] / begin = state<Browsing>,
      state<Browsing> + event<Scroll>[reaches_live] / clear = state<Following>,
      state<Browsing> + event<Scroll>[!reaches_live] / move,
      state<Browsing> + event<Resize> / resize,
      state<Browsing> + event<Live> / clear = state<Following>
    );
  }
};
}
class LogHistory {
public:
  LogHistory() : machine_{data_} {}
  LogHistory(const LogHistory&) = delete;
  LogHistory& operator=(const LogHistory&) = delete;
  [[nodiscard]] bool following() const { return machine_.is(boost::sml::state<log_interaction::Following>); }
  [[nodiscard]] std::size_t offset() const noexcept { return data_.offset; }
  [[nodiscard]] const std::vector<LogRow>& snapshot() const noexcept { return data_.snapshot; }
  void live() { machine_.process_event(log_interaction::Live{}); }
  void scroll(const std::deque<fl::presentation::LogEntry>& entries, int delta, std::size_t columns = log_columns, std::size_t visible = log_visible_rows) {
    resize(columns, visible);
    machine_.process_event(log_interaction::Scroll{entries,delta,std::max(std::size_t{1},columns),std::max(std::size_t{1},visible)});
  }
  void resize(std::size_t columns, std::size_t visible) {
    machine_.process_event(log_interaction::Resize{std::max(std::size_t{1},columns),std::max(std::size_t{1},visible)});
  }
private:
  log_interaction::Data data_;
  boost::sml::sm<log_interaction::Table> machine_;
};
} // namespace fl::mobile
