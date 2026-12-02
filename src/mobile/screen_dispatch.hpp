#pragma once
#include <functional>
#include <map>
#include <stdexcept>
#include <utility>
#include "layout.hpp"

namespace fl::mobile {
// Screen adapters supply their own layout, input and rendering policies.
// The event loop only needs to know the active route.
class ScreenDispatch {
public:
  struct Route {
    std::function<void(Rect)> configure;
    std::function<std::optional<Action>(float, float)> hit;
    std::function<void()> draw;
    std::function<bool()> valid = [] { return true; };
  };
  void add(Screen screen, Route route) {
    if (!route.configure || !route.hit || !route.draw || !route.valid)
      throw std::invalid_argument("incomplete screen route");
    if (!routes_.emplace(screen, std::move(route)).second)
      throw std::logic_error("duplicate screen route");
  }
  void configure(Screen screen, Rect canvas) const { routes_.at(screen).configure(canvas); }
  std::optional<Action> hit(Screen screen, float x, float y) const {
    return routes_.at(screen).hit(x, y);
  }
  void draw(Screen screen) const { routes_.at(screen).draw(); }
  bool valid(Screen screen) const { return routes_.at(screen).valid(); }
private:
  std::map<Screen, Route> routes_;
};
}
