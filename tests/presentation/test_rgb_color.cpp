#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include "fl/presentation/palette.hpp"
#include "fl/presentation/rgb_color.hpp"

using fl::presentation::RgbColor;

TEST_CASE("Native RGB interpolation preserves endpoints and clamps", "[presentation][color]") {
  constexpr RgbColor from{0, 100, 200};
  constexpr RgbColor to{200, 100, 0};
  STATIC_REQUIRE(RgbColor::interpolate(0.0F, from, to) == from);
  STATIC_REQUIRE(RgbColor::interpolate(1.0F, from, to) == to);
  STATIC_REQUIRE(RgbColor::interpolate(-1.0F, from, to) == from);
  STATIC_REQUIRE(RgbColor::interpolate(2.0F, from, to) == to);
  constexpr RgbColor midpoint{100, 100, 100};
  STATIC_REQUIRE(RgbColor::interpolate(0.5F, from, to) == midpoint);
  STATIC_REQUIRE(RgbColor::interpolate(0.3F, from, from) == from);
}

TEST_CASE("Native palette retains existing RGB values and rejects invalid indices", "[presentation][color]") {
  using fl::presentation::color_at;
  constexpr RgbColor background{16, 18, 28};
  constexpr RgbColor damage{236, 39, 63};
  constexpr RgbColor white{255, 255, 255};
  STATIC_REQUIRE(fl::presentation::palette.size() == 42);
  STATIC_REQUIRE(color_at(0) == background);
  STATIC_REQUIRE(color_at(4) == damage);
  STATIC_REQUIRE(color_at(41) == white);
  REQUIRE_THROWS_AS(color_at(42), std::out_of_range);
}
