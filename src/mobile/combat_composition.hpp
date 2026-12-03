#pragma once
#include "theme.hpp"
#include "component_layout.hpp"
#include "mobile/generated/combat_layout.hpp"

namespace fl::mobile {
// Coordinates are logical pixels; the renderer uses a single uniform scale.
struct CombatComposition {
  Rect title{}, settings{}, village{}, towers{}, status{}, heroes_heading{}, enemies_heading{}, battlefield{}, log{}, autoplay{}, footer{};
  std::array<Rect, party_slots> tabs{};
  std::array<Rect, member_slots> heroes{}, enemies{};
};
[[nodiscard]] constexpr CombatComposition compose_combat(Rect canvas) noexcept {
  CombatComposition out;
  const auto root = inset(canvas, theme::screen_padding);
  // The world owns the flexible center; HUD strips use fixed logical heights.
  const auto rows=arrange(root,Axis::Vertical,std::array{
    Track{36,0},Track{42,0},Track{0,1},Track{38,0},
    Track{38,0},Track{0,1},Track{12,0}},theme::component_gap);
  const auto header=arrange(rows[0],Axis::Horizontal,std::array{Track{0,1},Track{82,0},Track{34,0}},theme::component_gap);
  out.title=header[0]; out.village=header[1]; out.settings=header[2];
  std::array<Track,party_slots> tab_tracks{};
  for(auto& track:tab_tracks) track.flex=1;
  const auto summary=arrange(rows[1],Axis::Horizontal,std::array{Track{0,1},Track{100,0}},theme::component_gap);
  out.tabs=arrange(Rect{summary[0].x,summary[0].y+28,summary[0].w,14},Axis::Horizontal,tab_tracks,theme::compact_gap);
  out.status={summary[0].x,summary[0].y,summary[0].w,28}; out.towers=summary[1];
  out.battlefield=rows[2];
  std::array<Track,member_slots> cards{};
  for(auto& track:cards) track.flex=1;
  out.heroes=arrange(rows[3],Axis::Horizontal,cards,theme::compact_gap);
  out.enemies=arrange(rows[4],Axis::Horizontal,cards,theme::compact_gap);
  out.log=rows[5]; out.footer=rows[6];
  const auto status_controls=arrange(out.towers,Axis::Vertical,std::array{Track{0,1},Track{0,1}},theme::compact_gap);
  out.towers=status_controls[0]; out.autoplay=status_controls[1];
  return out;
}
[[nodiscard]] constexpr std::optional<Action> combat_hit(const CombatComposition& c,float x,float y,
    std::size_t parties,std::size_t members,std::size_t enemies = 0) noexcept {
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
  for (std::size_t i = 0; i < c.enemies.size() && i < enemies; ++i)
    if (c.enemies[i].contains(x, y)) return Action{ActionKind::InspectEnemy, i};
  return std::nullopt;
}
// Uniform scale: at least 360x640 in portrait; at least 720x540 in landscape.
struct CanvasMetrics { Rect bounds{}; float scale{}; };
[[nodiscard]] constexpr CanvasMetrics responsive_canvas(Rect safe) noexcept {
  if(safe.w<=0 || safe.h<=0) return {};
  const bool wide=safe.w>safe.h;
  const float scale=std::min(safe.w/(wide?720.0F:360.0F),safe.h/(wide?540.0F:640.0F));
  return {{0,0,safe.w/scale,safe.h/scale},scale};
}
} // namespace fl::mobile
