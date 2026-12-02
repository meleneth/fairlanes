#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include "fl/primitives/world_clock.hpp"

namespace fl::mobile {
inline constexpr int width = 360;
inline constexpr int height = 640;
// Compatibility canvas: the portrait screens still use their original coordinates.
// Tall portrait devices use the entire safe area; wide layouts migrate separately.
inline constexpr std::size_t party_slots = 5;
inline constexpr float tab_width = static_cast<float>(width) / party_slots;

struct Rect {
  float x, y, w, h;
  [[nodiscard]] constexpr bool contains(float px, float py) const noexcept {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
};
// Fit the fixed logical canvas inside a physical-pixel safe area.
[[nodiscard]] constexpr Rect fit_canvas(Rect safe) noexcept {
  if (safe.w <= 0 || safe.h <= 0) return {safe.x, safe.y, 0, 0};
  const float scale = std::min(safe.w / static_cast<float>(width),
                               safe.h / static_cast<float>(height));
  const float w = static_cast<float>(width) * scale;
  const float h = static_cast<float>(height) * scale;
  return {safe.x + (safe.w - w) / 2, safe.y + (safe.h - h) / 2, w, h};
}
// Transitional portrait layout fills tall screens; wide screens keep the
// aspect-preserving legacy canvas until their component compositions arrive.
[[nodiscard]] constexpr Rect portrait_canvas(Rect safe) noexcept {
  if (safe.w <= 0 || safe.h <= 0) return {safe.x, safe.y, 0, 0};
  if (safe.h / safe.w >= static_cast<float>(height) / static_cast<float>(width))
    return safe;
  return fit_canvas(safe);
}
struct Point { float x, y; };
[[nodiscard]] constexpr std::optional<Point> canvas_point(Rect canvas, float x, float y) noexcept {
  if (!canvas.contains(x, y)) return std::nullopt;
  return Point{(x - canvas.x) * static_cast<float>(width) / canvas.w,
               (y - canvas.y) * static_cast<float>(height) / canvas.h};
}
inline constexpr Rect autoplay_button{8, 574, 344, 40};
[[nodiscard]] constexpr Rect party_tab(std::size_t index) noexcept {
  return {static_cast<float>(index) * tab_width + 2, 33, tab_width - 4, 38};
}
inline constexpr std::size_t member_slots = 5;
inline constexpr Rect back_button{8, 574, 344, 40};
[[nodiscard]] constexpr Rect hero_card(std::size_t index) noexcept {
  return {8, 178 + static_cast<float>(index) * 59, 164, 53};
}
inline constexpr std::size_t equipment_slots = 14;
inline constexpr std::size_t inventory_page_size = 7;
inline constexpr Rect previous_page_button{8, 520, 108, 40};
inline constexpr Rect next_page_button{244, 520, 108, 40};
[[nodiscard]] constexpr Rect equipment_row(std::size_t index) noexcept {
  return {8, 138 + static_cast<float>(index) * 21, 344, 19};
}
[[nodiscard]] constexpr Rect inventory_row(std::size_t index) noexcept {
  return {8, 126 + static_cast<float>(index) * 54, 344, 50};
}
inline constexpr Rect update_apk_button{8, 300, 344, 40};
inline constexpr Rect settings_button{310, 75, 42, 44};
[[nodiscard]] constexpr Rect speed_button(std::size_t index) noexcept {
  return {8 + static_cast<float>(index % 4) * 87, 108 + static_cast<float>(index / 4) * 58, 82, 48};
}
inline constexpr Rect towers_button{222, 124, 130, 30};
inline constexpr std::size_t tower_slots = 5;
[[nodiscard]] constexpr Rect tower_row(std::size_t index) noexcept {
  return {8, 70 + static_cast<float>(index) * 58, 344, 52};
}
inline constexpr Rect floor_minus{8, 396, 70, 44};
inline constexpr Rect floor_plus{282, 396, 70, 44};
inline constexpr Rect floor_first{8, 448, 168, 44};
inline constexpr Rect floor_latest{184, 448, 168, 44};
inline constexpr Rect tower_confirm{8, 510, 344, 44};
inline constexpr Rect log_preview{8, 480, 344, 88};
inline constexpr Rect log_body{8, 48, 344, 462};
inline constexpr Rect log_older{8, 520, 108, 40};
inline constexpr Rect log_live{126, 520, 108, 40};
inline constexpr Rect log_newer{244, 520, 108, 40};
inline constexpr std::size_t log_capacity = 1000;
inline constexpr std::size_t log_visible_rows = 33;
inline constexpr Rect skills_button{220, 438, 132, 20};
inline constexpr Rect village_button{222, 82, 82, 38};
inline constexpr std::size_t skill_page_size = 5;
[[nodiscard]] constexpr Rect skill_row(std::size_t index) noexcept {
  return {8, 78 + static_cast<float>(index) * 46, 344, 42};
}
inline constexpr Rect skill_equip{8, 466, 168, 40};
inline constexpr Rect skill_unequip{184, 466, 168, 40};
inline constexpr Rect village_pub{8, 68, 344, 42};
inline constexpr Rect village_shop{8, 120, 344, 42};
inline constexpr Rect village_volunteer{8, 172, 344, 42};
inline constexpr Rect village_recruit{8, 224, 344, 42};
inline constexpr Rect village_objectives{8, 276, 344, 42};
inline constexpr std::size_t story_page_size = 6;
[[nodiscard]] constexpr Rect story_row(std::size_t index) noexcept {
  return {8, 96 + static_cast<float>(index) * 68, 344, 62};
}
enum class Screen { Combat, Character, Equipment, Settings, Towers, Log, Skills, Village, Dialogue, Recruitment, Objectives };
enum class ActionKind { SelectParty, ToggleAutoplay, InspectCharacter, Back, SelectSlot, EquipItem, PreviousPage, NextPage, OpenSettings, UpdateApk, SetOverdrive, OpenTowers, ChooseTower, FloorMinus, FloorPlus, FloorFirst, FloorLatest, ConfirmTower, OpenLog, LogOlder, LogNewer, LogLive, OpenSkills, ChooseSkill, EquipSkill, UnequipSkill, OpenVillage, OpenPub, BuyGear, OpenVolunteer, OpenRecruitment, OpenObjectives, StoryChoice, ClaimRecruit };

struct Action { ActionKind kind; std::size_t party{}; };

[[nodiscard]] constexpr std::optional<Action> hit_test(float x, float y,
                                                        std::size_t available, std::size_t members = 0, Screen screen = Screen::Combat, std::size_t visible_items = 0, bool has_previous = false, bool has_next = false) noexcept {
  if (screen == Screen::Skills) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    if (has_previous && previous_page_button.contains(x, y)) return Action{ActionKind::PreviousPage};
    if (has_next && next_page_button.contains(x, y)) return Action{ActionKind::NextPage};
    if (skill_equip.contains(x, y)) return Action{ActionKind::EquipSkill};
    if (skill_unequip.contains(x, y)) return Action{ActionKind::UnequipSkill};
    for (std::size_t i = 0; i < skill_page_size && i < visible_items; ++i)
      if (skill_row(i).contains(x, y)) return Action{ActionKind::ChooseSkill, i};
    return std::nullopt;
  }
  if (screen == Screen::Village) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    if (village_pub.contains(x, y)) return Action{ActionKind::OpenPub};
    if (village_shop.contains(x, y)) return Action{ActionKind::BuyGear};
    if (village_volunteer.contains(x, y)) return Action{ActionKind::OpenVolunteer};
    if (village_recruit.contains(x, y)) return Action{ActionKind::OpenRecruitment};
    if (village_objectives.contains(x, y)) return Action{ActionKind::OpenObjectives};
    return std::nullopt;
  }
  if (screen == Screen::Dialogue || screen == Screen::Recruitment || screen == Screen::Objectives) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    if (has_previous && previous_page_button.contains(x, y)) return Action{ActionKind::PreviousPage};
    if (has_next && next_page_button.contains(x, y)) return Action{ActionKind::NextPage};
    if (screen != Screen::Objectives)
      for (std::size_t i = 0; i < story_page_size && i < visible_items; ++i)
        if (story_row(i).contains(x, y)) return Action{
            screen == Screen::Dialogue ? ActionKind::StoryChoice : ActionKind::ClaimRecruit, i};
    return std::nullopt;
  }
  if (screen == Screen::Log) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    if (log_older.contains(x, y)) return Action{ActionKind::LogOlder};
    if (log_newer.contains(x, y)) return Action{ActionKind::LogNewer};
    if (log_live.contains(x, y)) return Action{ActionKind::LogLive};
    return std::nullopt;
  }
  if (screen == Screen::Towers) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    for (std::size_t i = 0; i < tower_slots; ++i)
      if (tower_row(i).contains(x, y)) return Action{ActionKind::ChooseTower, i};
    if (floor_minus.contains(x, y)) return Action{ActionKind::FloorMinus};
    if (floor_plus.contains(x, y)) return Action{ActionKind::FloorPlus};
    if (floor_first.contains(x, y)) return Action{ActionKind::FloorFirst};
    if (floor_latest.contains(x, y)) return Action{ActionKind::FloorLatest};
    if (tower_confirm.contains(x, y)) return Action{ActionKind::ConfirmTower};
    return std::nullopt;
  }
  if (screen == Screen::Settings) {
    if (update_apk_button.contains(x, y)) return Action{ActionKind::UpdateApk};
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    for (std::size_t i = 0; i < static_cast<std::size_t>(fl::primitives::WorldClock::kMaxBeatRateMultiplier); ++i)
      if (speed_button(i).contains(x, y)) return Action{ActionKind::SetOverdrive, i + 1};
    return std::nullopt;
  }
  if (screen == Screen::Equipment) {
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    if (has_previous && previous_page_button.contains(x, y)) return Action{ActionKind::PreviousPage};
    if (has_next && next_page_button.contains(x, y)) return Action{ActionKind::NextPage};
    for (std::size_t i = 0; i < inventory_page_size && i < visible_items; ++i)
      if (inventory_row(i).contains(x, y)) return Action{ActionKind::EquipItem, i};
    return std::nullopt;
  }
  if (screen == Screen::Character) {
    if (skills_button.contains(x, y)) return Action{ActionKind::OpenSkills};
    if (back_button.contains(x, y)) return Action{ActionKind::Back};
    for (std::size_t i = 0; i < equipment_slots; ++i)
      if (equipment_row(i).contains(x, y)) return Action{ActionKind::SelectSlot, i};
    return std::nullopt;
  }
  if (available > 0 && village_button.contains(x, y)) return Action{ActionKind::OpenVillage};
  if (available > 0 && log_preview.contains(x, y)) return Action{ActionKind::OpenLog};
  if (available > 0 && towers_button.contains(x, y)) return Action{ActionKind::OpenTowers};
  if (settings_button.contains(x, y)) return Action{ActionKind::OpenSettings};
  for (std::size_t i = 0; i < party_slots && i < available; ++i)
    if (party_tab(i).contains(x, y)) return Action{ActionKind::SelectParty, i};
  for (std::size_t i = 0; i < member_slots && i < members; ++i)
    if (hero_card(i).contains(x, y)) return Action{ActionKind::InspectCharacter, i};
  if (autoplay_button.contains(x, y)) return Action{ActionKind::ToggleAutoplay};
  return std::nullopt;
}
} // namespace fl::mobile
