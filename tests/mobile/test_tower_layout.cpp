#include <catch2/catch_test_macros.hpp>
#include "mobile/tower_layout.hpp"

using namespace fl::mobile;

TEST_CASE("Tower layout shares responsive render and input geometry") {
  for (const Rect canvas : {Rect{0, 0, 360, 640}, Rect{0, 0, 360, 800}, Rect{0, 0, 960, 540}}) {
    const auto layout = compose_towers(canvas);
    const auto hit = [&](Rect r) {
      return towers_hit(layout, r.x + r.w / 2, r.y + r.h / 2);
    };
    for (std::size_t i = 0; i < layout.rows.size(); ++i) {
      const auto row = layout.rows[i];
      CHECK(row.w > 0);
      CHECK(row.h > 0);
      const auto action = hit(row);
      REQUIRE(action);
      CHECK(action->kind == ActionKind::ChooseTower);
      CHECK(action->party == i);
      if (i > 0) CHECK(layout.rows[i - 1].y + layout.rows[i - 1].h <= row.y);
    }
    const auto check = [&](Rect r, ActionKind expected) {
      const auto action = hit(r);
      REQUIRE(action);
      CHECK(action->kind == expected);
    };
    check(layout.minus, ActionKind::FloorMinus);
    check(layout.plus, ActionKind::FloorPlus);
    check(layout.first, ActionKind::FloorFirst);
    check(layout.latest, ActionKind::FloorLatest);
    check(layout.regions.confirm, ActionKind::ConfirmTower);
    check(layout.regions.back, ActionKind::Back);
    CHECK_FALSE(hit(layout.floor));
    CHECK_FALSE(hit(layout.regions.feedback));
    CHECK(layout.regions.back.w == canvas.w - 2 * theme::screen_padding);
    CHECK(layout.regions.back.y + layout.regions.back.h <= canvas.h);
  }
}
