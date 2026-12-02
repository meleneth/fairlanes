#pragma once
#include "theme.hpp"
#include "component_layout.hpp"
#include "mobile/generated/combat_layout.hpp"

namespace fl::mobile {
// Coordinates are logical pixels; the renderer uses a single uniform scale.
struct CombatComposition {
  Rect title{}, settings{}, village{}, towers{}, status{}, heroes_heading{}, enemies_heading{}, log{}, autoplay{}, footer{};
  std::array<Rect, party_slots> tabs{};
  std::array<Rect, member_slots> heroes{}, enemies{};
};
[[nodiscard]] constexpr CombatComposition compose_combat(Rect canvas) noexcept {
  CombatComposition out;
  const auto root = inset(canvas, theme::screen_padding);
  const bool wide = canvas.w > canvas.h;
  const auto regions = wide ? generated::wide(root) : generated::portrait(root);
  out.title = regions.title;
  out.village = regions.village;
  out.settings = regions.settings;
  out.status = regions.status;
  out.towers = regions.towers;
  out.towers.h = std::min(30.0F, out.towers.h);
  out.log = regions.log;
  std::array<Track, party_slots> tab_tracks{};
  for (auto& track : tab_tracks) track.flex = 1;
  out.tabs = arrange(regions.party_tabs, Axis::Horizontal, tab_tracks, theme::component_gap);
  const auto group=[](Rect bounds,Rect& heading,auto& cards) {
    const auto parts=arrange(bounds,Axis::Vertical,std::array{Track{theme::heading_height,0},Track{0,1}},theme::compact_gap);
    heading=parts[0];
    std::array<Track,member_slots> tracks{};
    for(auto& track:tracks) track={theme::combatant_height,1};
    cards=arrange(parts[1],Axis::Vertical,tracks,theme::component_gap);
  };
  group(regions.heroes,out.heroes_heading,out.heroes);
  group(regions.enemies,out.enemies_heading,out.enemies);
  out.autoplay=regions.autoplay; out.footer=regions.footer;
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
// Uniform scale: at least 360x640 in portrait; at least 720x540 in landscape.
struct CanvasMetrics { Rect bounds{}; float scale{}; };
[[nodiscard]] constexpr CanvasMetrics responsive_canvas(Rect safe) noexcept {
  if(safe.w<=0 || safe.h<=0) return {};
  const bool wide=safe.w>safe.h;
  const float scale=std::min(safe.w/(wide?720.0F:360.0F),safe.h/(wide?540.0F:640.0F));
  return {{0,0,safe.w/scale,safe.h/scale},scale};
}
} // namespace fl::mobile
