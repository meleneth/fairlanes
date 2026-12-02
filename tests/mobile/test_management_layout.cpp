#include <catch2/catch_test_macros.hpp>
#include "mobile/management_layout.hpp"
using namespace fl::mobile;
TEST_CASE("Management geometry resolves input and visible rows together") {
  for(const auto viewport:{Rect{0,0,360,640},Rect{0,0,360,800},Rect{0,0,960,540}}) {
    const auto c=compose_management(viewport);
    for(std::size_t i=0;i<c.slots.size();++i) {
      const auto r=c.slots[i];
      REQUIRE(r.h>=14);
      const auto hit=management_hit(c,Screen::Character,r.x+1,r.y+1,0,false,false);
      REQUIRE(hit.has_value());
      REQUIRE(hit->kind==ActionKind::SelectSlot);
      REQUIRE(hit->party==i);
    }
    const auto r=c.items[0];
    REQUIRE_FALSE(management_hit(c,Screen::Equipment,r.x+1,r.y+1,0,false,false));
    REQUIRE(management_hit(c,Screen::Equipment,r.x+1,r.y+1,1,false,false)->kind==ActionKind::EquipItem);
    REQUIRE(c.character.back.y+c.character.back.h<=viewport.h);
    REQUIRE(c.skills.back.y+c.skills.back.h<=viewport.h);
  }
}
