#include "grand_central.hpp"

#include <deque>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "fl/tracy_shim.hpp"
#include <entt/entity/registry.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

// #include "fl/assert.hpp"
#include "fl/context.hpp"
#include "fl/ecs/components/is_account.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/systems/special_festival_event.hpp"
#include "fl/ecs/systems/consumable_system.hpp"
#include "fl/ecs/systems/visual_resolver.hpp"
#include "fl/generated/ftxer_composition_root.hpp"
#include "fl/monsters/register_monsters.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/fancy_log_sink.hpp"
#include "fl/primitives/hero_names.hpp"
#include "fl/primitives/logging.hpp"
#include "fl/primitives/member_data.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/primitives/party_names.hpp"
#include "fl/primitives/random_hub.hpp"
#include "fl/web_screen_bridge.hpp"
#include "fl/widgets/account_battle_view.hpp"
#include "fl/presentation/combat_log.hpp"
#include "fl/widgets/ftxer_ui_adapter.hpp"
#include "fl/widgets/log_wall.hpp"
#include "fl/widgets/root_component.hpp"

#include "sr/beat_bus.hpp"
namespace fl {

void GrandCentral::_create_initial_accounts() {
  ZoneScopedN("GrandCentral::create_initial_accounts");

  int party_index = 0;
  int player_index = 0;

  // The Pattern
  // create ID
  // pass to Data ctor
  // Data ctor takes a context?
  // Data can upgrade your context -
  // account_data.account_context(WorldCoreCtx &ctx)
  // party_data.party_context(AccountCtx &ctx);
  // party_ctx.party_loop_ctx();

  for (std::size_t a = 0; a < num_accounts_; ++a) {
    auto& account_data = accounts_.emplace_back(reg_.create(), record_progress_, tower_balance_);

    logger_.info("[yellow](Account " + std::to_string(a) + " initialized with ID " +
                 std::to_string(
                     static_cast<std::underlying_type_t<entt::entity>>(account_data.account_id())) +
                 ")");
    auto entity = account_data.account_id();
    reg_.emplace<fl::ecs::components::IsAccount>(entity, entity, account_data.log(), account_data);

    for (std::size_t p = 0; p < num_parties_per_account_; ++p) {
      auto party_name = party_names.at(party_index);

      auto account_ctx = account_context(account_data);

      auto party_id = reg_.create();
      auto& party_data = account_data.parties().emplace_back(party_id, account_ctx, party_name);
      reg_.emplace<fl::ecs::components::IsParty>(party_id, party_id, party_data);

      ++party_index;

      account_data.log().append_markup(
          "[green](Party " + party_name + " initialized with ID " +
          std::to_string(static_cast<std::underlying_type_t<entt::entity>>(party_data.party_id())) +
          ")");

      for (std::size_t m = 0; m < num_members_per_party_; ++m) {
        party_data.recruit_member(hero_names[player_index]);
        ++player_index;
      }

      if (!story_mode_ || !party_data.members().empty()) {
        fl::ecs::systems::SpecialFestivalEvent::grant_starting_drops(party_data.party_ctx());
        if (record_progress_)
          fl::ecs::systems::ConsumableSystem::grant_starter_pack(party_data.party_ctx());
      }
    }
    account_data.enable_roster_transfers();
  }

  TracyPlot("GC.AccountCount", static_cast<double>(accounts_.size()));
  TracyPlot("GC.PlayerCount", static_cast<double>(player_index));
}

GrandCentral::GrandCentral(uint8_t num_accounts, uint8_t num_parties_per_account,
                           uint8_t num_members_per_party, bool record_discoveries,
                           bool record_progress, std::optional<std::uint64_t> gameplay_seed,
                           bool story_mode, bool story_autoplay,
                           fl::primitives::TowerBalance tower_balance)
    : record_progress_(record_progress), story_mode_(story_mode), story_autoplay_(story_autoplay),
      tower_balance_(tower_balance), num_accounts_(num_accounts),
      num_parties_per_account_(num_parties_per_account),
      num_members_per_party_(num_members_per_party), reg_(), rng_(gameplay_seed), log_bus_(),
      logger_{log_bus_}, game_log_(std::make_unique<fl::presentation::CombatLog>()),
      fancy_log_sink_(std::make_unique<fl::primitives::FancyLogSink>(
          log_bus_, *game_log_, fl::primitives::LogLevel::trace)) {
  fl::monster::register_all_monsters();
  _create_initial_accounts();
  if (record_discoveries) {
    for (auto& account : accounts_) account.enable_discoveries(reg_);
  }
  if (story_mode) {
    for (std::size_t index = 0; index < accounts_.size(); ++index) {
      auto& account = accounts_[index];
      account.enable_origin_recruitment();
    }
  }
  if (story_mode && !accounts_.empty()) {
    objectives_ = std::make_unique<fl::primitives::ObjectiveSystem>(account_context(0));
    sync_origin_auto_progressions();
  }
  if (objectives_) objectives_->request_autoplay(story_autoplay_);
  if (record_progress_) {
    for (auto& account : accounts_) raid_milestones_.bind(account.raid_bus(), account.account_id());
  }
  for (std::size_t index = 0; index < accounts_.size(); ++index) {
    raid_log_subscriptions_.emplace_back(
        accounts_[index].raid_bus(), std::in_place_type<fl::events::RaidResolved>,
        [this, index](const auto& event) {
          const auto outcome = event.result == fl::events::RaidResult::Victory ? "victory"
                               : event.result == fl::events::RaidResult::MutualDestruction
                                   ? "wipe (mutual destruction)"
                                   : "wipe";
          logger_.info("Visitor raid: Account " + std::to_string(index + 1) + " - " + outcome +
                       "; " + std::to_string(event.parties) + " parties, " +
                       std::to_string(event.combat_beats) + " combat beats. " +
                       (event.result == fl::events::RaidResult::Victory
                            ? "Two exclusive trinkets awarded per party."
                            : "Await the next Visitor; no retries."));
        });
  }
  bootstrap_logs();
}

GrandCentral::~GrandCentral() {
  fancy_log_sink_.reset();

  // Components such as Poison, Freeze, and DireBleed own party-bus listener
  // handles. Destroy ECS components while AccountData/PartyData still own the
  // buses those handles disconnect from.
  reg_.clear();
}

// Convenience accessor if you want the root FTXUI component:
ftxui::Component GrandCentral::root_component() {
  // return log_wall_;
  // return account_battle_view_;
  return root_component_;
}

fl::context::AccountCtx GrandCentral::account_context(std::size_t idx) {
  return fl::context::AccountCtx{reg_, rng_, accounts_.at(idx)};
}

fl::context::AccountCtx GrandCentral::account_context(fl::primitives::AccountData& account) {
  return fl::context::AccountCtx{reg_, rng_, account};
}

void GrandCentral::main_loop(GrandCentralRunOptions opts) {
  ZoneScopedN("GrandCentral::main_loop");
  world_clock_.set_beat_rate_multiplier(opts.overdrive);

  std::uint64_t elapsed_beats = 0;

  auto cutoff_reached = [&] {
    if (!opts.cutoff_seconds) {
      return false;
    }

    const double elapsed_seconds =
        static_cast<double>(elapsed_beats) / world_clock_.effective_beats_per_wall_second();

    return elapsed_seconds >= *opts.cutoff_seconds;
  };

  /*  auto advance_one_beat = [&](const char *zone_name) {
    ZoneScopedN("BeatDispatch");
    std::scoped_lock lock(frame_mutex_);
    world_clock_.advance_beat();
    ++elapsed_beats;
    gc_beat_bus_.emit(seerin::Beat{});
  };
  */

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
              std::chrono::duration<double>(1.0 / world_clock_.effective_beats_per_wall_second()));

          TracyPlot("GC.EffectiveBeatRate",
                    static_cast<int64_t>(world_clock_.effective_beats_per_wall_second()));

          {
            ZoneScopedN("HeadlessBeatDispatch");
            std::scoped_lock lock(frame_mutex_);
            world_clock_.advance_beat();
            fl::ecs::systems::ConsumableSystem::expire_timed_buffs(
                reg_, world_clock_.elapsed_beats());
            ++elapsed_beats;
            gc_beat_bus_.emit(seerin::Beat{});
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

  auto ui = Renderer((ftxui::Component)root_component(), [&] {
    using clock = std::chrono::steady_clock;
    static auto last = clock::now();
    const auto now = clock::now();
    last = now;

    ZoneScopedN("Render");
    std::scoped_lock lock(frame_mutex_);
    resolve_visuals_for_render();

    return root_component()->Render();
  });

  auto* root = dynamic_cast<fl::generated::ftxer::CompositionRoot*>(root_component().get());
  ui = CatchEvent(ui, [&](Event e) {
    std::scoped_lock lock(frame_mutex_);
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
          std::chrono::duration<double>(1.0 / world_clock_.effective_beats_per_wall_second()));

      TracyPlot("GC.EffectiveBeatRate",
                static_cast<int64_t>(world_clock_.effective_beats_per_wall_second()));

      {
        ZoneScopedN("BeatDispatch");
        std::scoped_lock lock(frame_mutex_);
        world_clock_.advance_beat();
        fl::ecs::systems::ConsumableSystem::expire_timed_buffs(reg_,
                                                               world_clock_.elapsed_beats());
        ++elapsed_beats;
        gc_beat_bus_.emit(seerin::Beat{});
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

void GrandCentral::advance_beat() {
  std::scoped_lock lock(frame_mutex_);
  world_clock_.advance_beat();
  fl::ecs::systems::ConsumableSystem::expire_timed_buffs(reg_, world_clock_.elapsed_beats());
  gc_beat_bus_.emit(seerin::Beat{});
}

void GrandCentral::bootstrap_logs() {

  log_wall_ = ftxui::Make<fl::widgets::LogWall>(*game_log_, accounts_);

  logger_.info("[player_name](GrandCentral) online.");
  logger_.debug("Debug: registry currently empty.");
  logger_.warn("No encounters loaded yet.");
}

void GrandCentral::innervate_event_system(bool enable_visitors) {
  for (auto& account : accounts_) {
    account.hook_to_beat(account_context(account), gc_beat_bus_, world_clock_, enable_visitors);
  }
  if (objectives_)
    story_autoplay_sub_ = gc_beat_bus_.subscribe<seerin::Beat>([this](const seerin::Beat&) {
      objectives_->advance_autoplay();
      sync_origin_auto_progressions();
      for (auto& progression : origin_auto_progressions_) progression->evaluate();
    });
}

void GrandCentral::sync_origin_auto_progressions() {
  if (!objectives_ || accounts_.empty()) return;
  auto account = account_context(0);
  const auto party_count = account.account_data().parties().size();
  while (origin_auto_progressions_.size() < party_count) {
    origin_auto_progressions_.push_back(std::make_unique<fl::primitives::OriginAutoProgression>(
        account, origin_auto_progressions_.size(), objectives_->bus(),
        objectives_->autoplay_enabled()));
  }
}

void GrandCentral::build_ui() {
  log_wall_ = ftxui::Make<fl::widgets::LogWall>(*game_log_, accounts_);

  auto& account = accounts_.front();

  auto existing_ui = std::make_unique<fl::widgets::RootComponent>(
      fl::context::AccountCtx{reg_, rng_, account}, accounts_, *game_log_, world_clock_,
      &account.discoveries(), &raid_milestones_.bus(), objectives_.get());
  auto adapter = std::make_unique<fl::widgets::FtxerUiAdapter>(std::move(existing_ui));
  root_component_ = ftxui::Make<fl::generated::ftxer::CompositionRoot>(std::move(adapter));
}

bool GrandCentral::sandbox_requested() const {
  const auto* root =
      dynamic_cast<const fl::generated::ftxer::CompositionRoot*>(root_component_.get());
  return root && root->sandbox_requested();
}
void GrandCentral::resolve_visuals_for_render() {
  ZoneScopedN("ResolveVisualsForRender");
  for (auto& account : accounts_) {
    for (auto& party : account.parties()) {
      auto visual_time = seerin::uWu{};
      if (party.has_encounter()) {
        visual_time = party.encounter_data().visual_time();
      }

      for (const auto& member : party.members()) {
        fl::ecs::systems::VisualResolver::resolve_entity(reg_, member.member_id(), visual_time);
      }

      if (!party.has_encounter()) {
        continue;
      }

      auto& encounter = party.encounter_data();
      for (auto entity : encounter.attackers().members()) {
        fl::ecs::systems::VisualResolver::resolve_entity(reg_, entity, visual_time);
      }
      for (auto entity : encounter.defenders().members()) {
        fl::ecs::systems::VisualResolver::resolve_entity(reg_, entity, visual_time);
      }
    }
  }
}

} // namespace fl
