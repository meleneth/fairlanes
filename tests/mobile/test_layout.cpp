#include <catch2/catch_test_macros.hpp>
#include "mobile/combat_composition.hpp"
#include "mobile/settings_layout.hpp"
#include "mobile/log_layout.hpp"
#include "mobile/apk_update.hpp"
#include <string_view>

using namespace fl::mobile;

TEST_CASE("Responsive canvas covers the safe area uniformly") {
  for (const Rect safe : {Rect{12, 48, 1080, 1700}, Rect{0, 24, 1080, 2300}, Rect{0, 0, 1920, 1080}}) {
    const auto canvas = responsive_canvas(safe);
    REQUIRE(canvas.scale > 0);
    CHECK(canvas.bounds.x == 0);
    CHECK(canvas.bounds.y == 0);
    CHECK(canvas.bounds.w * canvas.scale >= safe.w - 0.01F);
    CHECK(canvas.bounds.w * canvas.scale <= safe.w + 0.01F);
    CHECK(canvas.bounds.h * canvas.scale >= safe.h - 0.01F);
    CHECK(canvas.bounds.h * canvas.scale <= safe.h + 0.01F);
  }
  CHECK(responsive_canvas({0, 0, 0, 0}).scale == 0);
}

TEST_CASE("Staging APK update uses only its fixed download URL") {
  const auto layout = compose_settings({0, 0, 360, 640});
  const auto update = layout.regions.update;
  const auto action = settings_hit(layout, update.x + 1, update.y + 1);
  REQUIRE(action);
  CHECK(action->kind == ActionKind::UpdateApk);
  CHECK_FALSE(settings_hit(layout, update.x + update.w, update.y + 1));
  int calls = 0;
  REQUIRE(request_apk_update([&](const char* url) {
    ++calls;
    CHECK(std::string_view{url} == "https://whirred.io/fairlanes-staging/mobile/fairlanes.apk");
    return true;
  }));
  CHECK(calls == 1);
  CHECK_FALSE(request_apk_update([](const char*) { return false; }));
}

TEST_CASE("Responsive full log controls and capacity track canvas dimensions") {
  const auto portrait = compose_log({0, 0, 360, 640});
  const auto wide = compose_log({0, 0, 960, 540});
  CHECK(wide.columns > portrait.columns);
  CHECK(portrait.visible_rows > 0);
  for (const auto& layout : {portrait, wide}) {
    const auto hit = [&](Rect r) { return log_hit(layout, r.x + r.w / 2, r.y + r.h / 2); };
    REQUIRE(hit(layout.older));
    CHECK(hit(layout.older)->kind == ActionKind::LogOlder);
    REQUIRE(hit(layout.live));
    CHECK(hit(layout.live)->kind == ActionKind::LogLive);
    REQUIRE(hit(layout.newer));
    CHECK(hit(layout.newer)->kind == ActionKind::LogNewer);
    REQUIRE(hit(layout.regions.back));
    CHECK(hit(layout.regions.back)->kind == ActionKind::Back);
    CHECK_FALSE(hit(layout.regions.body));
  }
}
