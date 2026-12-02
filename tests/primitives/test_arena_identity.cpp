#include <catch2/catch_test_macros.hpp>
#include "fl/primitives/arena_identity.hpp"

TEST_CASE("Arena selection stays within its encounter biome") {
  using namespace fl::primitives;
  for(std::size_t biome=0;biome<arena_biomes.size();++biome)
    for(std::size_t draw=0;draw<15;++draw)
      REQUIRE(arena_id_for(arena_biomes[biome],draw)==arena_ids[biome][draw%3]);
  for(std::size_t draw=0;draw<15;++draw)
    REQUIRE(arena_id_for({},draw)==arena_ids[draw/3][draw%3]);
}
