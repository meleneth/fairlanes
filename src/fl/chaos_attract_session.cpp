#include "chaos_attract_session.hpp"

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include "fl/primitives/world_clock.hpp"
#include "fl/tracy_shim.hpp"
#include "fl/web_screen_bridge.hpp"
#include "fl/widgets/chaos_attract_root.hpp"
#include "fl/widgets/root_chrome.hpp"

namespace fl {

ChaosAttractSession::ChaosAttractSession(primitives::WorldClock& clock, std::mutex& frame_mutex,
                                         std::function<void()> advance,
                                         std::function<void()> resolve_visuals,
                                         ftxui::Component battle_surface)
    : clock_(clock), frame_mutex_(frame_mutex), advance_(std::move(advance)),
      resolve_visuals_(std::move(resolve_visuals)),
      root_component_(ftxui::Make<fl::widgets::ChaosAttractRoot>(std::move(battle_surface))) {}

ChaosAttractExit ChaosAttractSession::main_loop(ChaosAttractRunOptions opts) {
  ZoneScopedN("ChaosAttractSession::main_loop");

  using namespace ftxui;

  auto* root = dynamic_cast<fl::widgets::ChaosAttractRoot*>(root_component_.get());
  auto result = ChaosAttractExit::Quit;
  std::atomic<bool> running{true};

  ScreenInteractive screen = ScreenInteractive::Fullscreen();
  WebScreenRegistration web_screen_registration{screen};
  screen.SetCursor(Screen::Cursor{.shape = Screen::Cursor::Hidden});

  const auto started_at = std::chrono::steady_clock::now();
  auto cutoff_reached = [&] {
    if (!opts.cutoff_seconds) {
      return false;
    }

    const auto elapsed = std::chrono::steady_clock::now() - started_at;
    return std::chrono::duration<double>(elapsed).count() >= *opts.cutoff_seconds;
  };

  auto ui = Renderer(root_component_, [&] {
    ZoneScopedN("ChaosAttractRender");
    if (cutoff_reached()) {
      running.store(false, std::memory_order_relaxed);
      screen.Exit();
    }

    std::scoped_lock lock(frame_mutex_);
    resolve_visuals_();
    return fl::widgets::render_root_chrome(clock_, root_component_->Render());
  });

  ui = CatchEvent(ui, [&](Event event) {
    if (event == Event::Character('q') || event == Event::Escape) {
      result = ChaosAttractExit::Quit;
      screen.Exit();
      return true;
    }

    if (event == Event::Return) {
      root->OnEvent(event);
      result = ChaosAttractExit::Begin;
      screen.Exit();
      return true;
    }

    return root->OnEvent(event);
  });

  std::jthread render_ticker([&](std::stop_token st) {
    using namespace std::chrono_literals;
    while (!st.stop_requested() && running.load(std::memory_order_relaxed)) {
      ZoneScopedN("ChaosAttractRenderTickerPost");
      screen.PostEvent(ftxui::Event::Custom);
      FrameMark;
      std::this_thread::sleep_for(33ms);
    }
  });

  std::jthread update_ticker([&](std::stop_token st) {
    using clock = std::chrono::steady_clock;
    auto next_tick = clock::now();

    while (!st.stop_requested() && running.load(std::memory_order_relaxed)) {
      ZoneScopedN("ChaosAttractFrameTick");
      if (cutoff_reached()) {
        running.store(false, std::memory_order_relaxed);
        screen.Exit();
        break;
      }

      const auto frame_dt =
          std::chrono::duration_cast<clock::duration>(std::chrono::duration<double>(
              1.0 / clock_.effective_beats_per_wall_second()));

      advance_();

      next_tick += frame_dt;
      std::this_thread::sleep_until(next_tick);
      FrameMark;
    }
  });

  screen.Loop(ui);
  running.store(false, std::memory_order_relaxed);

  return result;
}

} // namespace fl
