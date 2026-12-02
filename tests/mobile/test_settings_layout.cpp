#include <catch2/catch_test_macros.hpp>
#include "mobile/settings_layout.hpp"

using namespace fl::mobile;

TEST_CASE("Responsive settings share button geometry across orientations") {
  for (const Rect canvas : {Rect{0, 0, 360, 780}, Rect{0, 0, 960, 540}, Rect{0, 0, 360, 640}}) {
    const auto layout = compose_settings(canvas);
    const auto center = [](Rect r) { return Point{r.x + r.w / 2, r.y + r.h / 2}; };
    for (std::size_t i = 0; i < layout.speeds.size(); ++i) {
      const auto r = layout.speeds[i];
      CHECK(r.w > 0);
      CHECK(r.h > 0);
      const auto point = center(r);
      const auto action = settings_hit(layout, point.x, point.y);
      REQUIRE(action);
      CHECK(action->kind == ActionKind::SetOverdrive);
      CHECK(action->party == i + 1);
    }
    const auto update = center(layout.regions.update);
    const auto back = center(layout.regions.back);
    const auto debug = center(layout.regions.debug);
    const auto update_action = settings_hit(layout, update.x, update.y);
    const auto back_action = settings_hit(layout, back.x, back.y);
    REQUIRE(update_action);
    REQUIRE(back_action);
    CHECK(update_action->kind == ActionKind::UpdateApk);
    CHECK(back_action->kind == ActionKind::Back);
    CHECK_FALSE(settings_hit(layout, debug.x, debug.y));
    CHECK(layout.regions.back.w == canvas.w - 2 * theme::screen_padding);
    CHECK(layout.regions.diagnostics.h >= 130);
  }
}
