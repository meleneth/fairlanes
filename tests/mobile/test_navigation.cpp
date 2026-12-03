#include <catch2/catch_test_macros.hpp>
#include "mobile/navigation.hpp"
#include "mobile/component_layout.hpp"
#include "mobile/combat_composition.hpp"
using namespace fl::mobile;

TEST_CASE("Mobile navigation rejects illegal transitions and returns to parents") {
  Navigation nav;
  REQUIRE(nav.current() == Screen::Combat);
  REQUIRE_FALSE(nav.open<Screen::Skills>());
  REQUIRE(nav.open<Screen::Character>());
  REQUIRE(nav.open<Screen::Skills>());
  REQUIRE(nav.back());
  REQUIRE(nav.current() == Screen::Character);
  REQUIRE(nav.back());
  REQUIRE(nav.open<Screen::Village>());
  REQUIRE(nav.open<Screen::Recruitment>());
  REQUIRE(nav.back());
  REQUIRE(nav.current() == Screen::Village);
  nav.reset();
  REQUIRE(nav.current() == Screen::Combat);
  REQUIRE_FALSE(nav.back());
}
TEST_CASE("Component tracks divide space without overlap") {
  const auto rows = arrange(Rect{10, 20, 100, 200}, Axis::Vertical,
      std::array{Track{40, 0}, Track{20, 1}, Track{20, 2}}, 6);
  REQUIRE(rows[0].h == 40);
  REQUIRE(rows[1].y == 66);
  REQUIRE(rows[2].y == rows[1].y + rows[1].h + 6);
  REQUIRE(rows[2].y + rows[2].h == 220);
  const auto cramped = arrange(Rect{0, 0, 50, 50}, Axis::Horizontal,
      std::array{Track{40, 1}, Track{40, 1}}, 10);
  REQUIRE(cramped[0].w == 20);
  REQUIRE(cramped[1].x == 30);
  REQUIRE(cramped[1].w == 20);
}

TEST_CASE("Responsive combat uses uniform scale and shared hit rectangles") {
  const auto metrics = responsive_canvas({0, 24, 1080, 2300});
  REQUIRE(metrics.scale == 3);
  REQUIRE(metrics.bounds.w == 360);
  REQUIRE(metrics.bounds.h > 640);
  const auto portrait = compose_combat(metrics.bounds);
  REQUIRE(portrait.footer.y + portrait.footer.h <= metrics.bounds.h);
  REQUIRE(portrait.log.h > 88);
  const auto hero = portrait.heroes[2];
  const auto action = combat_hit(portrait, hero.x + 2, hero.y + 2, 1, 3);
  REQUIRE(action.has_value());
  REQUIRE(action->kind == ActionKind::InspectCharacter);
  REQUIRE(action->party == 2);
  REQUIRE_FALSE(combat_hit(portrait, hero.x + 2, hero.y + 2, 1, 2));
  const auto landscape = compose_combat(responsive_canvas({0,0,1920,1080}).bounds);
  REQUIRE(landscape.log.y >= landscape.enemies[0].y + landscape.enemies[0].h);
  REQUIRE(landscape.log.h > 0);
  REQUIRE(landscape.autoplay.y + landscape.autoplay.h <= landscape.heroes[4].y);
  REQUIRE(combat_hit(landscape, landscape.log.x + 1, landscape.log.y + 1, 1, 1)->kind == ActionKind::OpenLog);
}

TEST_CASE("Combat layouts preserve all five cards at minimum viewport size") {
  for (const Rect viewport : {Rect{0,0,360,640}, Rect{0,0,720,540}}) {
    const auto composition = compose_combat(viewport);
    for (const auto card : composition.heroes) {
      REQUIRE(card.h >= 38);
      REQUIRE(card.w >= 48);
      REQUIRE(composition.autoplay.y + composition.autoplay.h <= card.y);
    }
    for (const auto card : composition.enemies) {
      REQUIRE(card.h >= 38);
      REQUIRE(card.w >= 48);
    }
    REQUIRE(composition.log.h >= 88);
    REQUIRE(composition.footer.y + composition.footer.h <= viewport.h);
  }
}

TEST_CASE("Back cancels a gesture before navigating and is harmless at root") {
  Navigation nav;
  bool cancelled = false;
  const auto cancel = [&] { cancelled = true; };
  REQUIRE(nav.request_back(false, cancel) == BackResult::AtRoot);
  CHECK_FALSE(cancelled);
  REQUIRE(nav.open<Screen::Log>());
  CHECK(nav.request_back(true, cancel) == BackResult::CancelledGesture);
  CHECK(cancelled);
  CHECK(nav.current() == Screen::Log);
  CHECK(nav.request_back(false, cancel) == BackResult::Navigated);
  CHECK(nav.current() == Screen::Combat);
  CHECK(nav.request_back(false, cancel) == BackResult::AtRoot);
  REQUIRE(nav.open<Screen::Character>());
  REQUIRE(nav.open<Screen::Equipment>());
  CHECK(nav.request_back(false, cancel) == BackResult::Navigated);
  CHECK(nav.current() == Screen::Character);
}

TEST_CASE("SML lifecycle records only successful route transitions") {
  Navigation nav;
  const auto initial_revision = nav.lifecycle().revision;
  CHECK(nav.lifecycle().entered == Screen::Combat);
  CHECK_FALSE(nav.lifecycle().exited);
  CHECK_FALSE(nav.open<Screen::Skills>());
  CHECK(nav.lifecycle().revision == initial_revision);
  REQUIRE(nav.open<Screen::Character>());
  CHECK(nav.lifecycle().revision == initial_revision + 1);
  CHECK(nav.lifecycle().exited == Screen::Combat);
  CHECK(nav.lifecycle().entered == Screen::Character);
  REQUIRE(nav.open<Screen::Skills>());
  CHECK(nav.lifecycle().exited == Screen::Character);
  CHECK(nav.lifecycle().entered == Screen::Skills);
  const auto before_cancel = nav.lifecycle().revision;
  CHECK(nav.request_back(true, [] {}) == BackResult::CancelledGesture);
  CHECK(nav.lifecycle().revision == before_cancel);
  REQUIRE(nav.back());
  CHECK(nav.lifecycle().exited == Screen::Skills);
  CHECK(nav.lifecycle().entered == Screen::Character);
  nav.reset();
  CHECK(nav.lifecycle().exited == Screen::Character);
  CHECK(nav.lifecycle().entered == Screen::Combat);
  const auto at_root = nav.lifecycle().revision;
  CHECK_FALSE(nav.back());
  CHECK(nav.lifecycle().revision == at_root);
}

TEST_CASE("SML visitation exposes the current compile-time screen identity") {
  Navigation nav;
  const auto check = [&](Screen expected) {
    unsigned visits = 0;
    nav.visit([&](auto screen) {
      constexpr auto route = decltype(screen)::value;
      CHECK(route == expected);
      ++visits;
    });
    CHECK(visits == 1);
  };
  check(Screen::Combat);
  REQUIRE(nav.open<Screen::Village>());
  check(Screen::Village);
  REQUIRE(nav.open<Screen::Dialogue>());
  check(Screen::Dialogue);
  REQUIRE(nav.back());
  check(Screen::Village);
}

TEST_CASE("Native back intents cancel a gesture before navigating or resolving at root",
          "[mobile][navigation][events]") {
  using namespace fl::mobile;
  struct Gesture {
    bool held{true};
    bool active() const { return held; }
    void cancel() { held = false; }
  } gesture;
  Navigation navigation;
  BackBus bus;
  const BackIntents back{bus};
  int root_count = 0;
  auto root = bus.subscribe<BackAtRoot>([&](const auto&) { ++root_count; });
  REQUIRE(navigation.open<Screen::Character>());
  {
    BackWiring wiring{bus, navigation, gesture};
    back.publish(BackRequested{});
    CHECK_FALSE(gesture.active());
    CHECK(navigation.current() == Screen::Character);
    back.publish(BackRequested{});
    CHECK(navigation.current() == Screen::Combat);
    CHECK(root_count == 0);
    back.publish(BackRequested{});
    CHECK(root_count == 1);
  }
  back.publish(BackRequested{});
  CHECK(root_count == 1);
}

TEST_CASE("Enemy cards open inspection and combat equipment has a combat parent",
          "[mobile][navigation][inspection]") {
  using namespace fl::mobile;
  const auto composition = compose_combat({0, 0, 360, 640});
  const auto card = composition.enemies[0];
  CHECK_FALSE(combat_hit(composition, card.x + 1, card.y + 1, 1, 1));
  const auto hit = combat_hit(composition, card.x + 1, card.y + 1, 1, 1, 1);
  REQUIRE(hit);
  CHECK(hit->kind == ActionKind::InspectEnemy);
  Navigation navigation;
  REQUIRE(navigation.open<Screen::Equipment>());
  CHECK(navigation.current() == Screen::Equipment);
  REQUIRE(navigation.back());
  CHECK(navigation.current() == Screen::Combat);
}
