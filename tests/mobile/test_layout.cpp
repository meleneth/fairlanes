#include <catch2/catch_test_macros.hpp>
#include "mobile/layout.hpp"

using namespace fl::mobile;

TEST_CASE("Mobile party tabs use visible bounds and reject locked slots") {
  REQUIRE(hit_test(3, 34, 1)->kind == ActionKind::SelectParty);
  REQUIRE_FALSE(hit_test(73, 34, 5));
  REQUIRE_FALSE(hit_test(75, 34, 1));
  REQUIRE(hit_test(75, 34, 2)->party == 1);
  REQUIRE_FALSE(hit_test(360, 34, 5));
  REQUIRE_FALSE(hit_test(-1, 34, 5));
  REQUIRE_FALSE(hit_test(3, 71, 5));
}
TEST_CASE("Mobile autoplay action uses the rendered button bounds") {
  REQUIRE(hit_test(8, 574, 1)->kind == ActionKind::ToggleAutoplay);
  REQUIRE_FALSE(hit_test(352, 574, 1));
  REQUIRE_FALSE(hit_test(8, 614, 1));
  REQUIRE_FALSE(hit_test(8, 573, 1));
}
