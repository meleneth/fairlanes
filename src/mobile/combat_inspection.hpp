#pragma once

#include "battlefield_scene.hpp"
#include "inspection_layout.hpp"
#include "pointer_capture.hpp"

namespace fl::mobile {

class CombatInspection {
public:
  explicit CombatInspection(BattlefieldModels& models) : models_{models}, portrait_{models} {}
  [[nodiscard]] entt::entity manageable_player() const { return models_.manageable_inspection(); }
  [[nodiscard]] bool visible() const { return models_.inspection_details() != nullptr; }
  bool select(const fl::context::AccountReadCtx& account, entt::entity entity) {
    if (!models_.contains(entity)) return false;
    auto details = read_inspection_details(account, entity);
    if (!details || !models_.inspect(entity, std::move(*details))) return false;
    reset_controls();
    return true;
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
  void clear() {
    models_.clear_inspection();
    reset_controls();
  }

  [[nodiscard]] bool active() const { return hold_.active() || drag_.active(); }
  void cancel() { hold_.cancel(); drag_.cancel(); }
  bool begin(Rect bounds, PointerId id, float x, float y, std::uint64_t milliseconds) {
    if (!visible()) return false;
    const bool manageable = manageable_player() != entt::null;
    const auto layout = compose_inspection(bounds, affinity_menu_ && manageable);
    if (manageable && layout.equipment.contains(x, y) && hold_.begin(id, milliseconds))
      return true;
    return layout.body.contains(x, y) && drag_.begin(id);
  }
  void move(PointerId id, float dy) { scroll(-drag_.move(id, dy)); }
  void scroll(int rows) { offset_ = std::clamp(offset_ + rows, 0, max_offset_); }

  std::optional<Action> end(Rect bounds, PointerId id, float x, float y,
                            std::uint64_t milliseconds) {
    drag_.end(id);
    const auto length = hold_.release(id, milliseconds);
    if (!length || manageable_player() == entt::null ||
        !compose_inspection(bounds, affinity_menu_).equipment.contains(x, y))
      return std::nullopt;
    if (*length == PressLength::Long) {
      affinity_menu_ = true;
      return std::nullopt;
    }
    return Action{ActionKind::InspectEquipment};
  }
  void cancel(PointerId id) { hold_.cancel(id); drag_.end(id); }

  [[nodiscard]] std::optional<Action> hit(Rect bounds, float x, float y) const {
    const bool manageable = manageable_player() != entt::null;
    const auto layout = compose_inspection(bounds, affinity_menu_ && manageable);
    if (layout.close.contains(x, y)) return Action{ActionKind::Back};
    if (manageable && layout.details.contains(x, y)) return Action{ActionKind::InspectDetails};
    if (layout.up.contains(x, y)) return Action{ActionKind::InspectScrollUp};
    if (layout.down.contains(x, y)) return Action{ActionKind::InspectScrollDown};
    if (affinity_menu_ && manageable)
      for (std::size_t i = 0; i < layout.affinities.size(); ++i)
        if (layout.affinities[i].contains(x, y)) return Action{ActionKind::SetAffinity, i};
    return std::nullopt;
  }

  void draw(SDL_Renderer* renderer, Rect bounds, std::string_view feedback) {
    const auto* details = models_.inspection_details();
    if (!details) return;
    const bool manageable = manageable_player() != entt::null;
    const auto layout = compose_inspection(bounds, affinity_menu_ && manageable);
    fill(renderer, bounds, theme::log_panel);
    const auto columns = static_cast<std::size_t>(std::max(0.0F, layout.title.w) / theme::glyph_width);
    label(renderer, layout.title.x, layout.title.y, details->stats.name_.substr(0, columns));
    label(renderer, layout.title.x, layout.title.y + theme::log_row_height,
          "Level " + std::to_string(details->level));
    if (!portrait_.draw_portrait(renderer, layout.portrait))
      fill(renderer, layout.portrait, details->player ? theme::friendly : theme::hostile);
    if (manageable) {
      button(renderer, layout.details, "Details");
      chestplate(renderer, layout.equipment);
    }
    button(renderer, layout.close, "X");

    std::vector<std::string> rows;
    rows.push_back("HP " + std::to_string(details->stats.hp_) + "/" +
                   std::to_string(details->effective.max_hp));
    rows.emplace_back(details->player ? "Equipped skills" : "Witnessed skills");
    if (details->skills.empty() && !details->player) rows.emplace_back("None witnessed");
    rows.insert(rows.end(), details->skills.begin(), details->skills.end());
    rows.emplace_back("Active effects");
    if (details->effects.empty()) rows.emplace_back("None");
    rows.insert(rows.end(), details->effects.begin(), details->effects.end());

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
    if (affinity_menu_ && manageable) {
      constexpr std::array names{"Cloth", "Leather", "Plate"};
      for (std::size_t i = 0; i < names.size(); ++i)
        button(renderer, layout.affinities[i], names[i]);
    }
    if (manageable) label(renderer, layout.feedback.x, layout.feedback.y, feedback);
  }

private:
  void reset_controls() {
    affinity_menu_ = false;
    offset_ = 0;
    max_offset_ = 0;
    cancel();
  }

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

  BattlefieldModels& models_;
  bool affinity_menu_{};
  int offset_{};
  int max_offset_{};
  TimedPress hold_;
  RowDrag drag_{theme::log_row_height};
  BattlefieldScene portrait_;
};

} // namespace fl::mobile
