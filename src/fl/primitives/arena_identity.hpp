#pragma once
#include <array>
#include <cstddef>
#include <string_view>

namespace fl::primitives {
inline constexpr std::array<std::array<std::string_view,3>,5> arena_ids{{
  {"woodland_clearing","woodland_ancient_grove","woodland_overgrown_ruins"},
  {"plains_open_grassland","plains_standing_stones","plains_narrow_ravine"},
  {"swamp_sunken_causeway","swamp_rotwood_hollow","swamp_bog_islands"},
  {"caves_crystal_cavern","caves_fungal_grotto","caves_underground_chasm"},
  {"desert_dune_basin","desert_buried_temple","desert_rocky_canyon"}
}};
inline constexpr std::array<std::string_view,5> arena_biomes{
  "origin_woodland_tower","origin_plains_tower","origin_murky_swamp_tower",
  "origin_caves_tower","origin_desert_tower"
};
inline constexpr std::string_view arena_id_for(std::string_view biome,std::size_t draw) {
  for(std::size_t i=0;i<arena_biomes.size();++i)
    if(arena_biomes[i]==biome) return arena_ids[i][draw%arena_ids[i].size()];
  return arena_ids[(draw/3)%arena_ids.size()][draw%3];
}
} // namespace fl::primitives
