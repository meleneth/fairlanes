#include <catch2/catch_test_macros.hpp>
#include "fl/presentation/combat_log.hpp"

TEST_CASE("Combat log retains bounded raw entries without rendering", "[presentation][log]") {
  fl::presentation::CombatLog log{2};
  log.append_plain("[literal](text)");
  log.append_markup("[ok](victory)");
  REQUIRE(log.entries().front().text == "[literal](text)");
  REQUIRE_FALSE(log.entries().front().markup);
  REQUIRE(log.entries().back().markup);
  log.append_plain("next");
  REQUIRE(log.size() == 2);
  REQUIRE(log.entries().front().text == "[ok](victory)");
  log.set_max_entries(0);
  REQUIRE(log.max_entries() == 1);
  REQUIRE(log.entries().front().text == "next");
  log.clear();
  REQUIRE(log.empty());
}
