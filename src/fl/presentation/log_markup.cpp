#include "fl/presentation/log_markup.hpp"
#include <utility>

namespace fl::presentation {
std::vector<LogSpan> parse_log_markup(std::string_view s) {
  std::vector<LogSpan> parts;
  std::string plain;
  const size_t n = s.size();
  size_t i = 0;

  auto flush_plain = [&](std::string& buf) {
    if (!buf.empty()) {
      parts.push_back(LogSpan{buf, {}});
      buf.clear();
    }
  };

  while (i < n) {
    size_t lb = s.find('[', i);
    if (lb == std::string_view::npos) {
      plain.append(s.substr(i));
      break;
    }

    plain.append(s.substr(i, lb - i));

    size_t rb = s.find(']', lb + 1);
    if (rb == std::string_view::npos) {
      plain.push_back(s[lb]);
      i = lb + 1;
      continue;
    }

    if (rb + 1 >= n || s[rb + 1] != '(') {
      plain.append(s.substr(lb, rb - lb + 1));
      i = rb + 1;
      continue;
    }

    size_t rp = s.find(')', rb + 2);
    if (rp == std::string_view::npos) {
      plain.append(s.substr(lb));
      i = n;
      break;
    }

    std::string tag{s.substr(lb + 1, rb - (lb + 1))};
    std::string content{s.substr(rb + 2, rp - (rb + 2))};

    flush_plain(plain);

    parts.push_back(LogSpan{std::move(content), std::move(tag)});

    i = rp + 1;
  }

  flush_plain(plain);

  return parts;
}

} // namespace fl::presentation
