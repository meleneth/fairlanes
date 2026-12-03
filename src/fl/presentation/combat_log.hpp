#pragma once
#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <entt/entity/fwd.hpp>

namespace fl::presentation {
struct LogEntry {
  std::string text;
  bool markup{};
};

class CombatLog {
public:
  explicit CombatLog(std::size_t capacity = 512);
  void append_markup(std::string_view line);
  void append_plain(std::string_view line);
  void clear() noexcept;
  void set_max_entries(std::size_t capacity);
  [[nodiscard]] std::size_t max_entries() const noexcept { return capacity_; }
  [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
  [[nodiscard]] bool empty() const noexcept { return entries_.empty(); }
  [[nodiscard]] const std::deque<LogEntry>& entries() const noexcept { return entries_; }
  std::string name_tag_for(entt::handle target) const;
private:
  void append(std::string_view line, bool markup);
  std::size_t capacity_;
  std::deque<LogEntry> entries_;
};
} // namespace fl::presentation
