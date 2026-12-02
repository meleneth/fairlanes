#pragma once
#include "component_layout.hpp"

namespace fl::mobile {
// Coordinates are logical pixels; the renderer uses a single uniform scale.
struct CombatComposition {
  Rect title{}, settings{}, village{}, towers{}, status{}, heroes_heading{}, enemies_heading{}, log{}, autoplay{}, footer{};
  std::array<Rect, party_slots> tabs{};
  std::array<Rect, member_slots> heroes{}, enemies{};
};
[[nodiscard]] constexpr CombatComposition compose_combat(Rect canvas) noexcept {
  CombatComposition out;
  const auto root = inset(canvas, 8);
  const bool wide = canvas.w > canvas.h;
  const auto sections = arrange(root, Axis::Vertical,
      std::array{Track{32,0}, Track{38,0}, Track{wide ? 0.0F : 70.0F,0},
                 Track{wide ? 300.0F : 285.0F,1}, Track{wide ? 0.0F : 88.0F,wide ? 0.0F : 2.0F},
                 Track{40,0}, Track{12,0}}, 4);
  const auto top = arrange(sections[0], Axis::Horizontal,
      std::array{Track{100,1}, Track{82,0}, Track{34,0}}, 4);
  out.title=top[0]; out.village=top[1]; out.settings=top[2];
  std::array<Track,party_slots> tab_tracks{};
  for (auto& track : tab_tracks) track.flex=1;
  out.tabs=arrange(sections[1],Axis::Horizontal,tab_tracks,4);
  Rect battle=sections[3];
  if (wide) {
    const auto columns=arrange(battle,Axis::Horizontal,
      std::array{Track{336,2},Track{200,1}},8);
    battle=columns[0];
    out.log=columns[1];
    const auto status_tracks=arrange(battle,Axis::Vertical,
      std::array{Track{48,0},Track{0,1}},4);
    out.status=status_tracks[0]; battle=status_tracks[1];
  } else {
    out.status=sections[2]; out.log=sections[4];
  }
  out.towers={out.status.x+out.status.w-82,out.status.y,82,30};
  out.status.w=std::max(0.0F,out.status.w-86);
  const auto sides=arrange(battle,Axis::Horizontal,std::array{Track{0,1},Track{0,1}},8);
  const auto group=[](Rect bounds,Rect& heading,auto& cards) {
    const auto parts=arrange(bounds,Axis::Vertical,std::array{Track{16,0},Track{0,1}},2);
    heading=parts[0];
    std::array<Track,member_slots> tracks{};
    for(auto& track:tracks) track={53,1};
    cards=arrange(parts[1],Axis::Vertical,tracks,4);
  };
  group(sides[0],out.heroes_heading,out.heroes);
  group(sides[1],out.enemies_heading,out.enemies);
  out.autoplay=sections[5]; out.footer=sections[6];
  return out;
}
[[nodiscard]] constexpr std::optional<Action> combat_hit(const CombatComposition& c,float x,float y,
    std::size_t parties,std::size_t members) noexcept {
  if(c.settings.contains(x,y)) return Action{ActionKind::OpenSettings};
  for(std::size_t i=0;i<party_slots&&i<parties;++i)
    if(c.tabs[i].contains(x,y)) return Action{ActionKind::SelectParty,i};
  if(parties==0) return std::nullopt;
  if(c.village.contains(x,y)) return Action{ActionKind::OpenVillage};
  if(c.towers.contains(x,y)) return Action{ActionKind::OpenTowers};
  if(c.log.contains(x,y)) return Action{ActionKind::OpenLog};
  if(c.autoplay.contains(x,y)) return Action{ActionKind::ToggleAutoplay};
  for(std::size_t i=0;i<member_slots&&i<members;++i)
    if(c.heroes[i].contains(x,y)) return Action{ActionKind::InspectCharacter,i};
  return std::nullopt;
}
// Uniform scale: at least 360x640 in portrait; at least 640x440 in landscape.
struct CanvasMetrics { Rect bounds{}; float scale{}; };
[[nodiscard]] constexpr CanvasMetrics responsive_canvas(Rect safe) noexcept {
  if(safe.w<=0 || safe.h<=0) return {};
  const bool wide=safe.w>safe.h;
  const float scale=std::min(safe.w/(wide?640.0F:360.0F),safe.h/(wide?480.0F:640.0F));
  return {{0,0,safe.w/scale,safe.h/scale},scale};
}
} // namespace fl::mobile
