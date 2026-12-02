#pragma once
#include "log_view.hpp"
#include "pointer_capture.hpp"
#include "navigation.hpp"
#include "fl/context.hpp"

namespace fl::mobile {
class LogManagement {
  LogHistory history_;
  RowDrag drag_{theme::log_row_height};
  LogLayout layout_{compose_log({0, 0, static_cast<float>(width), static_cast<float>(height)})};
public:
  void configure(Rect canvas) {
    layout_ = compose_log(canvas);
    history_.resize(layout_.columns, layout_.visible_rows);
  }
  std::optional<Action> hit(float x, float y) const { return log_hit(layout_, x, y); }
  bool active() const { return drag_.active(); }
  void cancel() { drag_.cancel(); }
  void live() { history_.live(); }
  void end(PointerId id) { drag_.end(id); }
  bool begin(Screen screen, PointerId id, float x, float y) {
    return screen == Screen::Log && layout_.regions.body.contains(x, y) && drag_.begin(id);
  }
  void scroll(const fl::context::AccountReadCtx& account, std::size_t selected, Screen screen, int delta) {
    const auto& parties = account.account_data().parties();
    if (screen == Screen::Log && selected < parties.size())
      history_.scroll(parties[selected].log().entries(), delta, layout_.columns, layout_.visible_rows);
  }
  void move(const fl::context::AccountReadCtx& account, std::size_t selected, Screen screen, PointerId id, float dy) {
    scroll(account, selected, screen, drag_.move(id, dy));
  }
  bool handle(Action action, const fl::context::AccountReadCtx& account, std::size_t selected, Navigation& navigation) {
    switch (action.kind) {
    case ActionKind::OpenLog:
      live();
      navigation.open<Screen::Log>();
      return true;
    case ActionKind::LogOlder:
      scroll(account, selected, navigation.current(), static_cast<int>(layout_.visible_rows));
      return true;
    case ActionKind::LogNewer:
      scroll(account, selected, navigation.current(), -static_cast<int>(log_visible_rows));
      return true;
    case ActionKind::LogLive: live(); return true;
    default: return false;
    }
  }
  bool draw(SDL_Renderer* renderer, const fl::context::AccountReadCtx& account, std::size_t selected, Screen screen) const {
    const auto& parties = account.account_data().parties();
    if (screen != Screen::Log || selected >= parties.size()) return false;
    draw_log(renderer, parties[selected].log(), history_, layout_);
    return true;
  }
};
}
