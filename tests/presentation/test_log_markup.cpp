#include <catch2/catch_test_macros.hpp>
#include "fl/presentation/log_markup.hpp"

using fl::presentation::LogSpan;
using fl::presentation::parse_log_markup;

TEST_CASE("Log markup preserves semantic and palette tags", "[presentation][log]") {
  const std::vector<LogSpan> expected{
      {"Aldric", "player_name"}, {" uses ", {}}, {"Thump", "ability"},
      {" and ", {}}, {"Fine Plate", "palette_36"}, {"!", {}}};
  REQUIRE(parse_log_markup("[player_name](Aldric) uses [ability](Thump) and [palette_36](Fine Plate)!") == expected);
}

TEST_CASE("Log markup retains unknown tags and malformed text", "[presentation][log]") {
  const std::vector<LogSpan> unknown{{"hello", "unknown"}};
  REQUIRE(parse_log_markup("[unknown](hello)") == unknown);
  const std::vector<LogSpan> malformed{{"before [tag](unfinished", {}}};
  REQUIRE(parse_log_markup("before [tag](unfinished") == malformed);
  const std::vector<LogSpan> literal{{"literal [tag] text", {}}};
  REQUIRE(parse_log_markup("literal [tag] text") == literal);
  REQUIRE(parse_log_markup("").empty());
}
