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

TEST_CASE("Mobile canvas fits within safe area without stretching") {
  const auto canvas = fit_canvas({10, 20, 720, 1400});
  REQUIRE(canvas.x == 10);
  REQUIRE(canvas.y == 80);
  REQUIRE(canvas.w == 720);
  REQUIRE(canvas.h == 1280);
  REQUIRE_FALSE(canvas_point(canvas, 10, 79));
  REQUIRE_FALSE(canvas_point(canvas, 730, 80));
  REQUIRE(canvas_point(canvas, 370, 720)->x == 180);
  REQUIRE(canvas_point(canvas, 370, 720)->y == 320);
  REQUIRE_FALSE(canvas_point(fit_canvas({0, 0, 0, 0}), 0, 0));
}
