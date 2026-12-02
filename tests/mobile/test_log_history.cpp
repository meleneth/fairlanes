#include <catch2/catch_test_macros.hpp>
#include "mobile/log_history.hpp"
#include "fl/presentation/log_style.hpp"

TEST_CASE("Log markup colors survive line wrapping") {
  using namespace fl::mobile;
  fl::presentation::CombatLog log{1000};
  log.append_markup("[player_name](" + std::string(50, 'A') + ")[palette_36](item)");
  const auto rows = wrap_log(log.entries());
  REQUIRE(rows.size() == 2);
  REQUIRE(rows[0][0].text.size() == log_columns);
  REQUIRE(rows[1][0].tag == "player_name");
  REQUIRE(rows[1][1].tag == "palette_36");
  REQUIRE(fl::presentation::log_color("player_name") == fl::presentation::color_at(22));
  REQUIRE(fl::presentation::log_color("palette_36") == fl::presentation::color_at(36));
  REQUIRE_FALSE(fl::presentation::log_color("palette_999"));
  REQUIRE_FALSE(fl::presentation::log_color("unknown"));
}
TEST_CASE("Log history freezes while browsing and live resumes newest entries") {
  using namespace fl::mobile;
  constexpr std::size_t log_capacity = 1000;
  fl::presentation::CombatLog log{log_capacity};
  for (std::size_t i = 0; i < log_capacity + 10; ++i) log.append_plain(std::to_string(i));
  REQUIRE(log.size() == log_capacity);
  LogHistory history;
  history.scroll(log.entries(), 50);
  REQUIRE_FALSE(history.following());
  REQUIRE(history.offset() == 50);
  const auto old = history.snapshot().back().front().text;
  log.append_plain("new entry");
  REQUIRE(history.snapshot().back().front().text == old);
  history.scroll(log.entries(), -50);
  REQUIRE(history.following());
  REQUIRE(history.snapshot().empty());
}

TEST_CASE("Log state machine rejects browsing when all rows fit") {
  using namespace fl::mobile;
  fl::presentation::CombatLog log;
  log.append_plain("short log");
  LogHistory history;
  history.scroll(log.entries(), 100);
  REQUIRE(history.following());
  REQUIRE(history.offset()==0);
  REQUIRE(history.snapshot().empty());
}
