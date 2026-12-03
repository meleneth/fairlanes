#pragma once

#include "battlefield_scene.hpp"
#include "inspection_layout.hpp"
#include "pointer_capture.hpp"

#include "fl/ecs/components/timed_buffs.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/skills/skill_definition.hpp"

namespace fl::mobile {

class CombatInspection {
public:
  [[nodiscard]] entt::entity entity() const noexcept { return entity_; }
  [[nodiscard]] bool player() const noexcept { return player_; }
  [[nodiscard]] bool visible() const noexcept { return entity_ != entt::null; }
  void select(entt::entity entity, bool player) {
    entity_ = entity;
    player_ = player;
    affinity_menu_ = false;
    offset_ = 0;
    max_offset_ = 0;
    cancel();
  }
  bool dismiss() {
    if (affinity_menu_) {
      affinity_menu_ = false;
      return true;
    }
    if (!visible()) return false;
    clear();
    return true;
  }
  void clear() { select(entt::null, false); }

  [[nodiscard]] bool active() const { return hold_.active() || drag_.active(); }
  void cancel() { hold_.cancel(); drag_.cancel(); }
  bool begin(Rect bounds, PointerId id, float x, float y, std::uint64_t milliseconds) {
    if (!visible()) return false;
    const auto layout = compose_inspection(bounds, affinity_menu_);
    if (player_ && layout.equipment.contains(x, y) && hold_.begin(id, milliseconds))
      return true;
    return layout.body.contains(x, y) && drag_.begin(id);
  }
  void move(PointerId id, float dy) { scroll(-drag_.move(id, dy)); }
  void scroll(int rows) { offset_ = std::clamp(offset_ + rows, 0, max_offset_); }

  std::optional<Action> end(Rect bounds, PointerId id, float x, float y,
                            std::uint64_t milliseconds) {
    drag_.end(id);
    const auto length = hold_.release(id, milliseconds);
    if (!length || !compose_inspection(bounds, affinity_menu_).equipment.contains(x, y))
      return std::nullopt;
    if (*length == PressLength::Long) {
      affinity_menu_ = true;
      return std::nullopt;
    }
    return Action{ActionKind::InspectEquipment};
  }
  void cancel(PointerId id) { hold_.cancel(id); drag_.end(id); }

  [[nodiscard]] std::optional<Action> hit(Rect bounds, float x, float y) const {
    const auto layout = compose_inspection(bounds, affinity_menu_);
    if (layout.close.contains(x, y)) return Action{ActionKind::Back};
    if (player_ && layout.details.contains(x, y)) return Action{ActionKind::InspectDetails};
    if (layout.up.contains(x, y)) return Action{ActionKind::InspectScrollUp};
    if (layout.down.contains(x, y)) return Action{ActionKind::InspectScrollDown};
    if (affinity_menu_)
      for (std::size_t i = 0; i < layout.affinities.size(); ++i)
        if (layout.affinities[i].contains(x, y)) return Action{ActionKind::SetAffinity, i};
    return std::nullopt;
  }

  void draw(SDL_Renderer* renderer, Rect bounds, const fl::context::AccountReadCtx& account,
            std::string_view feedback) {
    using namespace fl::ecs::components;
    const auto& reg = account.reg();
    if (!reg.valid(entity_)) return;
    const auto* stats = reg.try_get<Stats>(entity_);
    if (!stats) return;
    const auto* xp = reg.try_get<TrackXP>(entity_);
    const auto* monster = reg.try_get<MonsterIdentity>(entity_);
    const auto layout = compose_inspection(bounds, affinity_menu_);
    fill(renderer, bounds, theme::log_panel);
    const auto columns = static_cast<std::size_t>(std::max(0.0F, layout.title.w) / theme::glyph_width);
    label(renderer, layout.title.x, layout.title.y, stats->name_.substr(0, columns));
    label(renderer, layout.title.x, layout.title.y + theme::log_row_height,
          "Level " + std::to_string(xp ? xp->level_ : 1));
    if (!portrait_.draw_portrait(renderer, layout.portrait,
          BattlefieldOccupant{entity_, true, equipment_appearance(reg, entity_),
                              monster ? std::optional{monster->kind} : std::nullopt}, !player_))
      fill(renderer, layout.portrait, player_ ? theme::friendly : theme::hostile);
    if (player_) {
      button(renderer, layout.details, "Details");
      chestplate(renderer, layout.equipment);
    }
    button(renderer, layout.close, "X");

    std::vector<std::string> rows;
    if (const auto* member = reg.try_get<PartyMember>(entity_)) {
      rows.emplace_back("Equipped skills");
      for (const auto skill : member->closet().skill_slots)
        if (skill) rows.push_back(fl::skills::display_name(*skill));
    } else {
      rows.emplace_back("Witnessed skills");
      const auto& discoveries = account.account_data().discoveries();
      const auto* grimoire = monster ? discoveries.monster_grimoire(monster->kind) : nullptr;
      if (grimoire)
        for (const auto skill : grimoire->witnessed_skills())
          rows.push_back(fl::skills::display_name(skill));
      if (rows.size() == 1) rows.emplace_back("None witnessed");
    }
    rows.emplace_back("Active effects");
    const auto before = rows.size();
    if (const auto* statuses = reg.try_get<CombatStatuses>(entity_))
      for (const auto& effect : statuses->effects)
        rows.push_back(std::string(effect.negative ? "- " : "+ ") + effect.name);
    if (const auto* buffs = reg.try_get<TimedBuffs>(entity_))
      for (const auto& effect : buffs->effects)
        rows.push_back("+ " + std::string(fl::consumables::display_name(effect.kind)));
    if (reg.all_of<Poison>(entity_)) rows.emplace_back("- Poison");
    if (reg.all_of<DireBleed>(entity_)) rows.emplace_back("- Dire Bleed");
    if (reg.all_of<Freeze>(entity_)) rows.emplace_back("- Frozen");
    if (rows.size() == before) rows.emplace_back("None");

    const int visible_rows = static_cast<int>(layout.body.h / theme::log_row_height);
    max_offset_ = std::max(0, static_cast<int>(rows.size()) - visible_rows);
    scroll(0);
    const auto body_columns = static_cast<std::size_t>(layout.body.w / theme::glyph_width);
    for (int row = 0; row < visible_rows && offset_ + row < static_cast<int>(rows.size()); ++row) {
      const auto& line = rows[static_cast<std::size_t>(offset_ + row)];
      label(renderer, layout.body.x, layout.body.y + static_cast<float>(row) * theme::log_row_height,
            line.substr(0, body_columns));
    }
    if (max_offset_ > 0) {
      button(renderer, layout.up, "^", false, offset_ > 0);
      button(renderer, layout.down, "v", false, offset_ < max_offset_);
    }
    if (affinity_menu_) {
      constexpr std::array names{"Cloth", "Leather", "Plate"};
      for (std::size_t i = 0; i < names.size(); ++i)
        button(renderer, layout.affinities[i], names[i]);
    }
    if (player_) label(renderer, layout.feedback.x, layout.feedback.y, feedback);
  }

private:
  static void chestplate(SDL_Renderer* renderer, Rect bounds) {
    fill(renderer, bounds, theme::button);
    const float x = bounds.x + bounds.w / 2;
    const float y = bounds.y + bounds.h / 2;
    const std::array<SDL_FPoint, 13> outline{{
        {x - 4, y - 8}, {x - 8, y - 6}, {x - 10, y - 1}, {x - 7, y + 1},
        {x - 6, y + 7}, {x, y + 9}, {x + 6, y + 7}, {x + 7, y + 1},
        {x + 10, y - 1}, {x + 8, y - 6}, {x + 4, y - 8}, {x, y - 5}, {x - 4, y - 8}}};
    SDL_SetRenderDrawColor(renderer, theme::icon.r, theme::icon.g, theme::icon.b, 255);
    SDL_RenderLines(renderer, outline.data(), static_cast<int>(outline.size()));
    SDL_RenderLine(renderer, x - 5, y + 3, x + 5, y + 3);
  }

  entt::entity entity_{entt::null};
  bool player_{};
  bool affinity_menu_{};
  int offset_{};
  int max_offset_{};
  TimedPress hold_;
  RowDrag drag_{theme::log_row_height};
  BattlefieldScene portrait_;
};

} // namespace fl::mobile
