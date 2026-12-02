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
struct Scroll { const std::deque<fl::presentation::LogEntry>& entries; int delta; };
struct Live {};
struct Data {
  std::size_t offset{};
  std::vector<LogRow> snapshot;
};
struct Table {
  auto operator()() const {
    using namespace sml;
    const auto can_browse = [](const Scroll& e) {
      return e.delta > 0 && wrap_log(e.entries).size() > log_visible_rows;
    };
    const auto begin = [](const Scroll& e, Data& d) {
      d.snapshot = wrap_log(e.entries);
      d.offset = std::min(d.snapshot.size()-log_visible_rows, static_cast<std::size_t>(e.delta));
    };
    const auto reaches_live = [](const Scroll& e, const Data& d) {
      return e.delta < 0 && static_cast<std::size_t>(-static_cast<long long>(e.delta)) >= d.offset;
    };
    const auto move = [](const Scroll& e, Data& d) {
      if (e.delta > 0) d.offset += std::min(d.snapshot.size()-log_visible_rows-d.offset,
                                           static_cast<std::size_t>(e.delta));
      else if (e.delta < 0) d.offset -= static_cast<std::size_t>(-static_cast<long long>(e.delta));
    };
    const auto clear = [](Data& d) { d.offset=0; d.snapshot.clear(); };
    return make_transition_table(
      *state<Following> + event<Scroll>[can_browse] / begin = state<Browsing>,
      state<Browsing> + event<Scroll>[reaches_live] / clear = state<Following>,
      state<Browsing> + event<Scroll>[!reaches_live] / move,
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
  void scroll(const std::deque<fl::presentation::LogEntry>& entries, int delta) {
    machine_.process_event(log_interaction::Scroll{entries,delta});
  }
private:
  log_interaction::Data data_;
  boost::sml::sm<log_interaction::Table> machine_;
};
} // namespace fl::mobile
