#include <catch2/catch_test_macros.hpp>
#include "mobile/navigation.hpp"
#include "mobile/component_layout.hpp"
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
