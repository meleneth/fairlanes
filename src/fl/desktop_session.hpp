#pragma once

#include <functional>
#include <optional>
#include <ftxui/component/component.hpp>

namespace fl {
class GrandCentral;

struct GrandCentralRunOptions {
  bool no_ui{false};
  int overdrive{1};
  std::optional<double> cutoff_seconds;
  // Return false to freeze gameplay beats while leaving the client view open.
  std::function<bool()> after_beat;
};

class DesktopSession {
public:
  explicit DesktopSession(GrandCentral& game) : game_(game) {}
  void main_loop(GrandCentralRunOptions opts = {});
  bool sandbox_requested() const;

private:
  GrandCentral& game_;
  ftxui::Component root_component_;
  void build_ui();
};
} // namespace fl
