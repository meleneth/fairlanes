#include <CLI/CLI.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <nlohmann/json.hpp>

#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

#include "fl/chaos_attract_session.hpp"
#include "fl/widgets/all_account_battle_screen.hpp"
#include "fl/grand_central.hpp"
#include "fl/desktop_session.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/regression/session.hpp"
#include "fl/widgets/fancy_log.hpp"
#include "fl/widgets/story_start_picker.hpp"
#include "fl/generated/ftxer_composition_root.hpp"
#include "fl/widgets/ftxer_ui_adapter.hpp"
#include "fl/widgets/root_component.hpp"
#include <memory>
#include <utility>

namespace {
fl::DesktopSession make_desktop(fl::GrandCentral& game) {
  return {game.world_clock(), game.frame_mutex(),
          [&game](const std::function<bool()>& after) { return game.advance_beat(after); },
          [&game] { game.resolve_visuals_for_render(); },
          [&game] {
            auto& account = game.accounts().front();
            auto root = std::make_unique<fl::widgets::RootComponent>(
                fl::context::AccountReadCtx{game.account_context(account).reg(), account},
                game.accounts(), game.game_log(), game.world_clock(), &account.discoveries(),
                &game.raid_milestones().bus(), game.objectives(),
                fl::presentation::RateIntents{game.session_bus()},
                fl::presentation::RateOutcomes{game.session_bus()});
            auto adapter = std::make_unique<fl::widgets::FtxerUiAdapter>(std::move(root));
            return ftxui::Make<fl::generated::ftxer::CompositionRoot>(std::move(adapter));
          }};
}
} // namespace

int main(int argc, char** argv) {
  using fl::GrandCentral;

  CLI::App app{"fairlanes"};

  fl::DesktopRunOptions opts;
  bool skip_chaos_attract = false;
  bool story_autoplay = false;
  std::string replay_path;
  fl::primitives::TowerBalance tower_balance;

  app.add_flag("--no-ui", opts.no_ui, "Run headless (no FTXUI screen)");
  app.add_flag("--skip-chaos-attract", skip_chaos_attract,
               "Start normal gameplay without the Chaos Attract screen");
  app.add_flag("--story-autoplay", story_autoplay,
               "Follow the Ruby-authored opening story route automatically");
  app.add_option("--replay", replay_path, "Open and verify a combat recording in the client view");

  app.add_option("--overdrive", opts.overdrive,
                 "Beat-rate multiplier 1-" +
                     std::to_string(fl::primitives::WorldClock::kMaxBeatRateMultiplier))
      ->check(CLI::Range(1, fl::primitives::WorldClock::kMaxBeatRateMultiplier));

  app.add_option("--cutoff-seconds", opts.cutoff_seconds, "Stop after this many simulated seconds")
      ->check(CLI::PositiveNumber);
  app.add_option("--tower-max-level", tower_balance.maximum_monster_level,
                 "Monster level represented by 100% tower scaling")
      ->check(CLI::PositiveNumber);
  app.add_option("--tower-max-hp", tower_balance.maximum_monster_hp,
                 "Monster HP represented by 100% tower scaling")
      ->check(CLI::PositiveNumber);
  app.add_option("--tower-max-attack", tower_balance.maximum_monster_attack,
                 "Monster Attack represented by 100% tower scaling")
      ->check(CLI::PositiveNumber);

  CLI11_PARSE(app, argc, argv);

  try {
    if (!replay_path.empty()) {
      const auto expected = fl::regression::read_recording(replay_path);
      const auto replay_options = fl::regression::options_from_recording(expected);
      fl::GrandCentral replay_world{1, 1, fl::regression::party_size_for(replay_options.fixture), false, false, replay_options.seed, false, false, replay_options.tower_balance};
      fl::regression::Session replay{replay_options, {replay_world.account_context(0), replay_world.world_clock(), [&replay_world] { replay_world.advance_beat(); }, [&replay_world] { replay_world.innervate_event_system(false); }}};
      if (auto divergence = replay.first_divergence(expected)) {
        throw std::runtime_error(*divergence);
      }
      std::optional<std::string> divergence;
      auto after_beat = [&] {
        replay.observe_beat();
        divergence = replay.first_divergence(expected);
        if (divergence) {
          replay_world.accounts().front().parties().front().log().append_plain(
              "Replay divergence: " + *divergence);
          return false;
        }
        if (replay.finished()) {
          replay_world.accounts().front().parties().front().log().append_plain(
              "Replay verified: " + std::string(replay.outcome()));
          return false;
        }
        return true;
      };
      replay_world.world_clock().set_beat_rate_multiplier(opts.overdrive);
      if (opts.no_ui) {
        while (!replay.finished()) {
          replay.advance_beat();
          divergence = replay.first_divergence(expected);
          if (divergence) break;
        }
      } else {
        opts.after_beat = after_beat;
        make_desktop(replay_world).main_loop(opts);
      }
      if (divergence) {
        std::cerr << "replay divergence: " << *divergence << '\n';
        return 2;
      }
      if (!replay.finished()) {
        std::cerr << "replay interrupted before terminal result\n";
        return 3;
      }
      std::cout << "replay verified: outcome=" << replay.outcome() << " beats=" << replay.beats()
                << " uwu=" << replay.uwu() << " path=" << replay_path << '\n';
      return 0;
    }

    if (!opts.no_ui && !skip_chaos_attract) {
      GrandCentral attract_game{8, 5, 5, false, false};
      attract_game.innervate_event_system(false);
      fl::ChaosAttractSession attract{
          attract_game.world_clock(), attract_game.frame_mutex(),
          [&attract_game] { attract_game.advance_beat(); },
          [&attract_game] { attract_game.resolve_visuals_for_render(); },
          ftxui::Make<fl::widgets::AllAccountBattleScreen>(attract_game.reg(), attract_game.accounts())};
      const auto attract_exit =
          attract.main_loop(fl::ChaosAttractRunOptions{.cutoff_seconds = opts.cutoff_seconds});
      if (attract_exit != fl::ChaosAttractExit::Begin) {
        return 0;
      }
      const auto story_mode = fl::widgets::choose_story_start_mode();
      if (story_mode == fl::widgets::StoryStartMode::Cancel) return 0;
      story_autoplay = story_mode == fl::widgets::StoryStartMode::Autoplay;
    }

    GrandCentral gc{1, 1, 0, true, true, std::nullopt, true, story_autoplay, tower_balance};
    gc.innervate_event_system();
    auto desktop = make_desktop(gc);
    desktop.main_loop(opts);
    if (desktop.sandbox_requested()) {
      GrandCentral sandbox{8, 5, 5, true, true, std::nullopt, false, false, tower_balance};
      sandbox.innervate_event_system();
      make_desktop(sandbox).main_loop(opts);
    }
  } catch (const std::exception& ex) {
    std::cerr << "fairlanes: " << ex.what() << '\n';
    return 1;
  } catch (...) {
    std::cerr << "fairlanes: unknown fatal error\n";
    return 1;
  }

  return 0;
}
