#pragma once

#include <functional>
#include <optional>
#include <mutex>
#include <utility>
#include <ftxui/component/component.hpp>

namespace fl {
namespace primitives { class WorldClock; }

struct DesktopRunOptions {
  bool no_ui{false};
  int overdrive{1};
  std::optional<double> cutoff_seconds;
  // Return false to freeze gameplay beats while leaving the client view open.
  std::function<bool()> after_beat;
};

class DesktopSession {
public:
  using BeatDriver = std::function<bool(const std::function<bool()>&)>;
  DesktopSession(primitives::WorldClock& clock, std::mutex& frame_mutex,
                 BeatDriver advance, std::function<void()> resolve_visuals,
                 std::function<ftxui::Component()> make_root)
      : clock_(clock), frame_mutex_(frame_mutex), advance_(std::move(advance)),
        resolve_visuals_(std::move(resolve_visuals)), make_root_(std::move(make_root)) {}
  void main_loop(DesktopRunOptions opts = {});
  bool sandbox_requested() const;

private:
  primitives::WorldClock& clock_;
  std::mutex& frame_mutex_;
  BeatDriver advance_;
  std::function<void()> resolve_visuals_;
  std::function<ftxui::Component()> make_root_;
  ftxui::Component root_component_;
};
} // namespace fl
