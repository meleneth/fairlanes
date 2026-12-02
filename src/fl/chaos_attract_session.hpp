#pragma once

#include <functional>
#include <mutex>
#include <utility>
#include <optional>

#include <ftxui/component/component.hpp>

namespace fl {

namespace primitives { class WorldClock; }

struct ChaosAttractRunOptions {
  std::optional<double> cutoff_seconds;
};

enum class ChaosAttractExit {
  Begin,
  Quit,
};

class ChaosAttractSession {
public:
  ChaosAttractSession(primitives::WorldClock& clock, std::mutex& frame_mutex,
                      std::function<void()> advance, std::function<void()> resolve_visuals,
                      ftxui::Component battle_surface);

  [[nodiscard]] ChaosAttractExit main_loop(ChaosAttractRunOptions opts = {});

private:
  primitives::WorldClock& clock_;
  std::mutex& frame_mutex_;
  std::function<void()> advance_;
  std::function<void()> resolve_visuals_;
  ftxui::Component root_component_;
};

} // namespace fl
