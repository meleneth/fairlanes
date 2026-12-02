#include "fl/desktop_session.hpp"

#include <atomic>
#include <chrono>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <ftxui/component/screen_interactive.hpp>
#include "fl/grand_central.hpp"
#include "fl/generated/ftxer_composition_root.hpp"
#include "fl/tracy_shim.hpp"
#include "fl/web_screen_bridge.hpp"
#include "fl/widgets/ftxer_ui_adapter.hpp"
#include "fl/widgets/root_component.hpp"

namespace fl {
void DesktopSession::main_loop(GrandCentralRunOptions opts) {
  ZoneScopedN("GrandCentral::main_loop");
  game_.world_clock().set_beat_rate_multiplier(opts.overdrive);

  std::uint64_t elapsed_beats = 0;

  auto cutoff_reached = [&] {
    if (!opts.cutoff_seconds) {
      return false;
    }

    const double elapsed_seconds =
        static_cast<double>(elapsed_beats) / game_.world_clock().effective_beats_per_wall_second();

    return elapsed_seconds >= *opts.cutoff_seconds;
  };

  if (opts.no_ui) {
    std::atomic<bool> running{true};
    std::exception_ptr update_error;

    std::jthread update_ticker([&](std::stop_token st) {
      try {
        using clock = std::chrono::steady_clock;
        auto next_tick = clock::now();

        while (!st.stop_requested() && running.load(std::memory_order_relaxed)) {
          ZoneScopedN("HeadlessFrameTick");

          if (cutoff_reached()) {
            running.store(false, std::memory_order_relaxed);
            break;
          }

          const auto frame_dt = std::chrono::duration_cast<clock::duration>(
              std::chrono::duration<double>(1.0 / game_.world_clock().effective_beats_per_wall_second()));

          TracyPlot("GC.EffectiveBeatRate",
                    static_cast<int64_t>(game_.world_clock().effective_beats_per_wall_second()));

          {
            ZoneScopedN("HeadlessBeatDispatch");
            game_.advance_beat();
            ++elapsed_beats;
          }

          FrameMark;
          next_tick += frame_dt;
          std::this_thread::sleep_until(next_tick);
        }
      } catch (...) {
        update_error = std::current_exception();
        running.store(false, std::memory_order_relaxed);
      }
    });

    update_ticker.join();
    if (update_error) {
      std::rethrow_exception(update_error);
    }
    return;
  }

  build_ui();

  using namespace ftxui;

  ScreenInteractive screen = ScreenInteractive::Fullscreen();
  WebScreenRegistration web_screen_registration{screen};
  screen.SetCursor(Screen::Cursor{.shape = Screen::Cursor::Hidden});

  auto ui = Renderer((ftxui::Component)root_component_, [&] {
    using clock = std::chrono::steady_clock;
    static auto last = clock::now();
    const auto now = clock::now();
    last = now;

    ZoneScopedN("Render");
    std::scoped_lock lock(game_.frame_mutex());
    game_.resolve_visuals_for_render();

    return root_component_->Render();
  });

  auto* root = dynamic_cast<fl::generated::ftxer::CompositionRoot*>(root_component_.get());
  ui = CatchEvent(ui, [&](Event e) {
    std::scoped_lock lock(game_.frame_mutex());
    root->OnEvent(e);
    if (root->quit_requested()) {
      screen.Exit();
    }
    // Events are routed exactly once, including those the root does not handle.
    return true;
  });

  std::atomic<bool> running = true;
  std::atomic<bool> beats_enabled = true;

  std::jthread render_ticker([&](std::stop_token st) {
    using namespace std::chrono_literals;
    while (!st.stop_requested() && running.load(std::memory_order_relaxed)) {
      ZoneScopedN("RenderTickerPost");
      screen.PostEvent(ftxui::Event::Custom);
      FrameMark;
      std::this_thread::sleep_for(33ms);
    }
  });

  std::jthread update_ticker([&](std::stop_token st) {
    using clock = std::chrono::steady_clock;

    auto next_tick = clock::now();

    while (!st.stop_requested() && running.load(std::memory_order_relaxed)) {
      ZoneScopedN("FrameTick");

      if (!beats_enabled.load(std::memory_order_relaxed)) {
        std::this_thread::sleep_for(std::chrono::milliseconds{33});
        continue;
      }

      if (cutoff_reached()) {
        running.store(false, std::memory_order_relaxed);
        screen.Exit();
        break;
      }

      const auto frame_dt = std::chrono::duration_cast<clock::duration>(
          std::chrono::duration<double>(1.0 / game_.world_clock().effective_beats_per_wall_second()));

      TracyPlot("GC.EffectiveBeatRate",
                static_cast<int64_t>(game_.world_clock().effective_beats_per_wall_second()));

      {
        ZoneScopedN("BeatDispatch");
        game_.advance_beat();
        ++elapsed_beats;
        std::scoped_lock lock(game_.frame_mutex());
        if (opts.after_beat && !opts.after_beat()) {
          beats_enabled.store(false, std::memory_order_relaxed);
        }
      }

      next_tick += frame_dt;
      std::this_thread::sleep_until(next_tick);
      FrameMark;
    }
  });

  screen.Loop(ui);
  running.store(false, std::memory_order_relaxed);
}

void DesktopSession::build_ui() {
  auto& account = game_.accounts().front();

  auto existing_ui = std::make_unique<fl::widgets::RootComponent>(
      game_.account_context(account), game_.accounts(), game_.game_log(), game_.world_clock(),
      &account.discoveries(), &game_.raid_milestones().bus(), game_.objectives());
  auto adapter = std::make_unique<fl::widgets::FtxerUiAdapter>(std::move(existing_ui));
  root_component_ = ftxui::Make<fl::generated::ftxer::CompositionRoot>(std::move(adapter));
}

bool DesktopSession::sandbox_requested() const {
  const auto* root =
      dynamic_cast<const fl::generated::ftxer::CompositionRoot*>(root_component_.get());
  return root && root->sandbox_requested();
}
} // namespace fl
