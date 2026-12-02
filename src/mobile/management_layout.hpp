#pragma once
#include "theme.hpp"
#include "mobile/generated/combat_layout.hpp"
namespace fl::mobile {
template<std::size_t N>
constexpr auto list_rows(Rect bounds, float gap=theme::component_gap) {
  std::array<Track,N> tracks{};
  for(auto& track:tracks) track.flex=1;
  return arrange(bounds,Axis::Vertical,tracks,gap);
}
struct PageRegions { Rect previous{}, label{}, next{}; };
constexpr PageRegions page_regions(Rect bounds) {
  const auto parts=arrange(bounds,Axis::Horizontal,std::array{Track{0,1},Track{0,1},Track{0,1}},theme::component_gap);
  return {parts[0],parts[1],parts[2]};
}
struct ManagementLayout {
  generated::CharacterRegions character{};
  generated::EquipmentRegions equipment{};
  generated::SkillsRegions skills{};
  std::array<Rect,equipment_slots> slots{};
  std::array<Rect,inventory_page_size> items{};
  std::array<Rect,skill_page_size> learned{};
  Rect manage{}, equip{}, unequip{};
  std::array<Rect,3> affinities{};
  PageRegions item_pages{}, skill_pages{};
};
constexpr ManagementLayout compose_management(Rect canvas) {
  ManagementLayout out;
  const auto root=inset(canvas,theme::screen_padding);
  const bool wide=canvas.w>canvas.h;
  out.character=wide?generated::character_wide(root):generated::character_portrait(root);
  out.equipment=wide?generated::equipment_wide(root):generated::equipment_portrait(root);
  out.skills=wide?generated::skills_wide(root):generated::skills_portrait(root);
  auto slot_area=out.character.equipment;
  slot_area.y+=18; slot_area.h=std::max(0.0F,slot_area.h-18);
  const float affinity_height=std::min(26.0F,slot_area.h*0.15F);
  out.affinities=arrange({slot_area.x,slot_area.y,slot_area.w,affinity_height},
    Axis::Horizontal,std::array{Track{0,1},Track{0,1},Track{0,1}},theme::compact_gap);
  slot_area.y+=affinity_height+theme::compact_gap;
  slot_area.h=std::max(0.0F,slot_area.h-affinity_height-theme::compact_gap);
  out.slots=list_rows<equipment_slots>(slot_area,theme::compact_gap);
  out.items=list_rows<inventory_page_size>(out.equipment.items);
  out.learned=list_rows<skill_page_size>(out.skills.items);
  out.manage={out.character.skills.x+out.character.skills.w-82,out.character.skills.y,82,22};
  const auto commands=arrange(out.skills.commands,Axis::Horizontal,std::array{Track{0,1},Track{0,1}},theme::component_gap);
  out.equip=commands[0];out.unequip=commands[1];
  out.item_pages=page_regions(out.equipment.pages);
  out.skill_pages=page_regions(out.skills.pages);
  return out;
}
constexpr bool management_screen(Screen screen) {
  return screen==Screen::Character||screen==Screen::Equipment||screen==Screen::Skills;
}
constexpr std::optional<Action> management_hit(const ManagementLayout& c,Screen screen,float x,float y,
    std::size_t visible,bool previous,bool next) {
  if(!management_screen(screen))return std::nullopt;
  if(screen==Screen::Character) {
    if(c.character.back.contains(x,y))return Action{ActionKind::Back};
    for(std::size_t i=0;i<c.affinities.size();++i)if(c.affinities[i].contains(x,y))return Action{ActionKind::SetAffinity,i};
    if(c.manage.contains(x,y))return Action{ActionKind::OpenSkills};
    for(std::size_t i=0;i<c.slots.size();++i)if(c.slots[i].contains(x,y))return Action{ActionKind::SelectSlot,i};
    return std::nullopt;
  }
  const bool skills=screen==Screen::Skills;
  const auto& pages=skills?c.skill_pages:c.item_pages;
  if((skills?c.skills.back:c.equipment.back).contains(x,y))return Action{ActionKind::Back};
  if(previous&&pages.previous.contains(x,y))return Action{ActionKind::PreviousPage};
  if(next&&pages.next.contains(x,y))return Action{ActionKind::NextPage};
  if(skills&&c.equip.contains(x,y))return Action{ActionKind::EquipSkill};
  if(skills&&c.unequip.contains(x,y))return Action{ActionKind::UnequipSkill};
  const auto rows=skills?std::span<const Rect>{c.learned}:std::span<const Rect>{c.items};
  for(std::size_t i=0;i<rows.size()&&i<visible;++i)
    if(rows[i].contains(x,y))return Action{skills?ActionKind::ChooseSkill:ActionKind::EquipItem,i};
  return std::nullopt;
}
}
