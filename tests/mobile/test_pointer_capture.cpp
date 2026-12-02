#include <catch2/catch_test_macros.hpp>
#include "mobile/pointer_capture.hpp"
#include "mobile/theme.hpp"

using namespace fl::mobile;

TEST_CASE("Pointer capture is exclusive to its initiating contact") {
  PointerCapture capture;
  const PointerId a{PointerDevice::Touch, 1, 2};
  const PointerId b{PointerDevice::Touch, 1, 3};
  const PointerId mouse{PointerDevice::Mouse, 1, 2};
  REQUIRE(capture.begin(a));
  CHECK_FALSE(capture.begin(b));
  CHECK_FALSE(capture.release(mouse));
  CHECK_FALSE(capture.release(b));
  CHECK(capture.owns(a));
  CHECK(capture.release(a));
  CHECK_FALSE(capture.active());
  CHECK(capture.begin(mouse));
  capture.cancel();
  CHECK_FALSE(capture.active());
}

TEST_CASE("Row drag preserves fractional movement and cancels cleanly") {
  RowDrag drag{theme::log_row_height};
  const PointerId a{PointerDevice::Touch, 1, 2};
  const PointerId b{PointerDevice::Touch, 1, 3};
  REQUIRE(drag.begin(a));
  CHECK(drag.move(a, 8) == 0);
  CHECK(drag.move(b, 100) == 0);
  CHECK(drag.move(a, 8) == 1);
  drag.end(b);
  CHECK(drag.active());
  CHECK(drag.move(a, -16) == -1);
  CHECK(drag.move(a, 10) == 0);
  drag.cancel();
  CHECK(drag.move(a, 100) == 0);
  REQUIRE(drag.begin(a));
  CHECK(drag.move(a, 4) == 0);
  drag.end(a);
  CHECK_FALSE(drag.active());
}
