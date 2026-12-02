#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace fl::presentation {
struct LogSpan {
  std::string text;
  std::string tag;
  bool operator==(const LogSpan&) const = default;
};

// Preserve unknown tags for the renderer to resolve or display unstyled.
[[nodiscard]] std::vector<LogSpan> parse_log_markup(std::string_view markup);
} // namespace fl::presentation
