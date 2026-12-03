#pragma once

#include <cstddef>
#include <optional>
#include "fl/primitives/world_clock.hpp"

namespace fl::mobile {
// Initial desktop window dimensions; runtime geometry comes from the safe area.
inline constexpr int width = 360;
inline constexpr int height = 640;
inline constexpr std::size_t party_slots = 5;
inline constexpr std::size_t member_slots = 5;
inline constexpr std::size_t equipment_slots = 14;
inline constexpr std::size_t inventory_page_size = 7;
inline constexpr std::size_t tower_slots = 5;
inline constexpr std::size_t log_visible_rows = 33;
inline constexpr std::size_t skill_page_size = 5;
inline constexpr std::size_t story_page_size = 6;

struct Rect {
  float x, y, w, h;
  [[nodiscard]] constexpr bool contains(float px, float py) const noexcept {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
};
struct Point { float x, y; };

enum class Screen { Combat, Character, Equipment, Settings, Towers, Log, Skills, Village, Dialogue, Recruitment, Objectives, Bestiary, ChaosAttract };
enum class ActionKind { SelectParty, ToggleAutoplay, InspectCharacter, InspectEnemy, InspectDetails, InspectEquipment, InspectScrollUp, InspectScrollDown, Back, SelectSlot, EquipItem, PreviousPage, NextPage, OpenSettings, UpdateApk, SetOverdrive, OpenTowers, ChooseTower, FloorMinus, FloorPlus, FloorFirst, FloorLatest, ConfirmTower, OpenLog, LogOlder, LogNewer, LogLive, OpenSkills, ChooseSkill, EquipSkill, UnequipSkill, OpenVillage, OpenPub, BuyGear, OpenVolunteer, OpenRecruitment, OpenObjectives, StoryChoice, ClaimRecruit, SetAffinity };

struct Action { ActionKind kind; std::size_t party{}; };

} // namespace fl::mobile
