#include <catch2/catch_test_macros.hpp>
#include "mobile/layout.hpp"
#include "mobile/apk_update.hpp"
#include <string_view>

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

TEST_CASE("Mobile character navigation uses visible hero cards and isolates screens") {
  REQUIRE_FALSE(hit_test(10, 180, 1, 0));
  REQUIRE(hit_test(10, 180, 1, 1)->kind == ActionKind::InspectCharacter);
  REQUIRE_FALSE(hit_test(10, 234, 1, 5));
  REQUIRE(hit_test(10, 415, 1, 5)->party == 4);
  REQUIRE_FALSE(hit_test(10, 415, 1, 4));
  REQUIRE_FALSE(hit_test(190, 180, 1, 5));
  REQUIRE_FALSE(hit_test(10, 180, 1, 5, Screen::Character));
  REQUIRE(hit_test(10, 580, 1, 5, Screen::Character)->kind == ActionKind::Back);
  REQUIRE_FALSE(hit_test(3, 34, 1, 5, Screen::Character));
}

TEST_CASE("Mobile equipment controls respect screen and page bounds") {
  REQUIRE(hit_test(9, 139, 1, 1, Screen::Character)->kind == ActionKind::SelectSlot);
  REQUIRE(hit_test(9, 412, 1, 1, Screen::Character)->party == 13);
  REQUIRE_FALSE(hit_test(9, 157, 1, 1, Screen::Character));
  REQUIRE(hit_test(9, 127, 1, 1, Screen::Equipment, 1)->kind == ActionKind::EquipItem);
  REQUIRE_FALSE(hit_test(9, 181, 1, 1, Screen::Equipment, 1));
  REQUIRE_FALSE(hit_test(9, 521, 1, 1, Screen::Equipment, 1));
  REQUIRE(hit_test(9, 521, 1, 1, Screen::Equipment, 1, true)->kind == ActionKind::PreviousPage);
  REQUIRE(hit_test(245, 521, 1, 1, Screen::Equipment, 7, false, true)->kind == ActionKind::NextPage);
  REQUIRE(hit_test(9, 580, 1, 1, Screen::Equipment)->kind == ActionKind::Back);
}

TEST_CASE("Mobile overdrive settings use the engine speed limit and isolate input") {
  REQUIRE(hit_test(320, 90, 1)->kind == ActionKind::OpenSettings);
  REQUIRE_FALSE(hit_test(320, 90, 1, 1, Screen::Character));
  for (int speed = 1; speed <= fl::primitives::WorldClock::kMaxBeatRateMultiplier; ++speed) {
    const auto bounds = speed_button(static_cast<std::size_t>(speed - 1));
    const auto action = hit_test(bounds.x + 1, bounds.y + 1, 1, 1, Screen::Settings);
    REQUIRE(action.has_value());
    REQUIRE(action->kind == ActionKind::SetOverdrive);
    REQUIRE(action->party == static_cast<std::size_t>(speed));
  }
  REQUIRE_FALSE(hit_test(3, 34, 1, 1, Screen::Settings));
  REQUIRE(hit_test(9, 580, 1, 1, Screen::Settings)->kind == ActionKind::Back);
}

TEST_CASE("Mobile log and tower controls do not leak into combat") {
  REQUIRE(hit_test(10, 490, 1)->kind == ActionKind::OpenLog);
  REQUIRE(hit_test(230, 130, 1)->kind == ActionKind::OpenTowers);
  REQUIRE(hit_test(9, 521, 1, 1, Screen::Log)->kind == ActionKind::LogOlder);
  REQUIRE(hit_test(127, 521, 1, 1, Screen::Log)->kind == ActionKind::LogLive);
  REQUIRE_FALSE(hit_test(10, 180, 1, 1, Screen::Log));
  REQUIRE(hit_test(9, 70, 1, 1, Screen::Towers)->kind == ActionKind::ChooseTower);
  REQUIRE(hit_test(9, 511, 1, 1, Screen::Towers)->kind == ActionKind::ConfirmTower);
}

TEST_CASE("Mobile skills and village routes isolate input") {
  REQUIRE(hit_test(225, 440, 1, 1, Screen::Character)->kind == ActionKind::OpenSkills);
  REQUIRE(hit_test(9, 80, 1, 1, Screen::Skills, 1)->kind == ActionKind::ChooseSkill);
  REQUIRE_FALSE(hit_test(9, 126, 1, 1, Screen::Skills, 1));
  REQUIRE(hit_test(9, 467, 1, 1, Screen::Skills)->kind == ActionKind::EquipSkill);
  REQUIRE(hit_test(230, 90, 1)->kind == ActionKind::OpenVillage);
  REQUIRE(hit_test(9, 70, 1, 1, Screen::Village)->kind == ActionKind::OpenPub);
  REQUIRE(hit_test(9, 225, 1, 1, Screen::Village)->kind == ActionKind::OpenRecruitment);
  REQUIRE(hit_test(9, 97, 1, 1, Screen::Dialogue, 1)->kind == ActionKind::StoryChoice);
  REQUIRE_FALSE(hit_test(9, 97, 1, 1, Screen::Objectives, 1));
  REQUIRE(hit_test(9, 97, 1, 1, Screen::Recruitment, 1)->kind == ActionKind::ClaimRecruit);
}

TEST_CASE("Tall portrait compatibility canvas uses all safe pixels") {
  const auto canvas = portrait_canvas({0, 24, 1080, 2300});
  REQUIRE(canvas.y == 24);
  REQUIRE(canvas.h == 2300);
  REQUIRE(canvas.w == 1080);
  const auto point = canvas_point(canvas, 540, 1174);
  REQUIRE(point.has_value());
  REQUIRE(point->x == 180);
  REQUIRE(point->y == 320);
  REQUIRE(portrait_canvas({0, 0, 1920, 1080}).w < 1920);
}

TEST_CASE("Staging APK update uses only its fixed download URL") {
  REQUIRE(hit_test(9, 301, 1, 0, Screen::Settings)->kind == ActionKind::UpdateApk);
  REQUIRE_FALSE(hit_test(352, 301, 1, 0, Screen::Settings));
  REQUIRE_FALSE(hit_test(9, 340, 1, 0, Screen::Settings));
  const auto other = hit_test(9, 301, 1, 0, Screen::Combat);
  REQUIRE((!other || other->kind != ActionKind::UpdateApk));
  int calls = 0;
  REQUIRE(request_apk_update([&](const char* url) {
    ++calls;
    CHECK(std::string_view{url} == "https://whirred.io/fairlanes-staging/mobile/fairlanes.apk");
    return true;
  }));
  CHECK(calls == 1);
  CHECK_FALSE(request_apk_update([](const char*) { return false; }));
}

TEST_CASE("Short portrait safe areas retain full width and matching touch coordinates") {
  const Rect safe{12, 48, 1080, 1700};
  const auto canvas = portrait_canvas(safe);
  CHECK(canvas.x == safe.x);
  CHECK(canvas.y == safe.y);
  CHECK(canvas.w == safe.w);
  CHECK(canvas.h == safe.h);
  const auto point = canvas_point(canvas, safe.x + safe.w / 2, safe.y + safe.h / 2);
  REQUIRE(point.has_value());
  CHECK(point->x == 180);
  CHECK(point->y == 320);
  CHECK_FALSE(canvas_point(canvas, safe.x + safe.w, safe.y));
  const auto landscape = portrait_canvas({0, 0, 1920, 1080});
  CHECK(landscape.w < 1920);
  CHECK(landscape.h == 1080);
}
