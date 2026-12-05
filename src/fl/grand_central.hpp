#pragma once
#include "fl/primitives/raid_milestones.hpp"
// INTERNAL: Do not include from engine code.

#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <entt/entity/registry.hpp>

#include "fl/context.hpp"
#include "fl/fwd.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/discovery_journal.hpp"
#include "fl/primitives/logging.hpp"
#include "fl/primitives/objective_system.hpp"
#include "fl/primitives/origin_auto_progression.hpp"
#include "fl/primitives/random_hub.hpp"
#include "fl/primitives/tower_balance.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/primitives/beat_scheduler.hpp"
#include "sr/beat_bus.hpp"

namespace fl {

class GrandCentral {
public:
  GrandCentral(uint8_t num_accounts, uint8_t num_parties_per_account, uint8_t num_members_per_party,
               bool record_discoveries = true, bool record_progress = true,
               std::optional<std::uint64_t> gameplay_seed = std::nullopt, bool story_mode = false,
               bool story_autoplay = false, fl::primitives::TowerBalance tower_balance = {});
  ~GrandCentral();

  fl::primitives::RaidMilestones& raid_milestones() {
    return raid_milestones_;
  }
  fl::primitives::ObjectiveSystem* objectives() {
    return objectives_.get();
  }

  // ---- accessors (refs only, no ownership leaks) ----
  uint8_t num_accounts() const noexcept {
    return num_accounts_;
  }
  uint8_t num_parties_per_account() const noexcept {
    return num_parties_per_account_;
  }
  uint8_t num_members_per_party() const noexcept {
    return num_members_per_party_;
  }

  entt::registry& reg() noexcept {
    return reg_;
  }
  const fl::primitives::DiscoveryJournal& discoveries() const noexcept {
    return accounts_.front().discoveries();
  }
  const entt::registry& reg() const noexcept {
    return reg_;
  }

  fl::primitives::RandomHub& rng() noexcept {
    return rng_;
  }
  const fl::primitives::RandomHub& rng() const noexcept {
    return rng_;
  }

  fl::primitives::LogBus& log_bus() noexcept {
    return log_bus_;
  }
  fl::primitives::Logger& logger() noexcept {
    return logger_;
  }
  fl::primitives::WorldClock& world_clock() noexcept {
    return world_clock_;
  }
  const fl::primitives::WorldClock& world_clock() const noexcept {
    return world_clock_;
  }

  std::mutex& frame_mutex() noexcept {
    return frame_mutex_;
  }

  std::deque<fl::primitives::AccountData>& accounts() noexcept {
    return accounts_;
  }
  const std::deque<fl::primitives::AccountData>& accounts() const noexcept {
    return accounts_;
  }

  fl::presentation::CombatLog& game_log() noexcept {
    return *game_log_;
  }
  fl::primitives::FancyLogSink& fancy_log_sink() noexcept {
    return *fancy_log_sink_;
  }

  seerin::BeatBus& beat_bus() noexcept {
    return gc_beat_bus_;
  }

  fl::events::SessionBus& session_bus() noexcept { return session_bus_; }
  [[nodiscard]] double presentation_seconds() const noexcept {
    return beat_scheduler_.presentation_seconds();
  }
  [[nodiscard]] double animation_seconds() const noexcept {
    return beat_scheduler_.animation_seconds();
  }
  [[nodiscard]] bool simulation_autoplay() const noexcept {
    return objectives_ ? objectives_->autoplay_enabled() : beat_scheduler_.autoplay();
  }

  // ---- behavior ----
  fl::context::AccountCtx account_context(std::size_t idx);
  fl::context::AccountCtx account_context(fl::primitives::AccountData& account);

  void innervate_event_system(bool enable_visitors = true);
  void advance_beat();
  // Observe the completed beat under the same frame lock.
  bool advance_beat(const std::function<bool()>& after_beat);
  void resolve_visuals_for_render();

private:
  // ---- owned state ----
  bool record_progress_{true};
  bool story_mode_{false};
  bool story_autoplay_{false};
  fl::primitives::TowerBalance tower_balance_{};
  uint8_t num_accounts_{8};
  uint8_t num_parties_per_account_{5};
  uint8_t num_members_per_party_{5};

  entt::registry reg_;
  fl::primitives::RandomHub rng_;
  fl::primitives::LogBus log_bus_;
  fl::primitives::Logger logger_;
  fl::primitives::WorldClock world_clock_;
  std::mutex frame_mutex_;
  seerin::BeatBus gc_beat_bus_;
  seerin::BeatSub story_autoplay_sub_{};

  std::deque<fl::primitives::AccountData> accounts_;
  fl::primitives::RaidMilestones raid_milestones_;
  std::unique_ptr<fl::primitives::ObjectiveSystem> objectives_;
  std::vector<std::unique_ptr<fl::primitives::OriginAutoProgression>> origin_auto_progressions_;
  std::vector<fl::events::ScopedRaidListener> raid_log_subscriptions_;

  std::unique_ptr<fl::presentation::CombatLog> game_log_;
  std::unique_ptr<fl::primitives::FancyLogSink> fancy_log_sink_;

  fl::events::SessionBus session_bus_;
  fl::primitives::BeatScheduler beat_scheduler_{world_clock_, [this] { advance_beat(); }};
  fl::primitives::BeatSchedulerWiring beat_wiring_{session_bus_, beat_scheduler_};
  fl::events::SessionBus::Subscription<fl::events::RenderPreparationRequested> render_sub_{
      session_bus_.subscribe<fl::events::RenderPreparationRequested>(
          [this](const auto&) { resolve_visuals_for_render(); })};

  fl::events::SessionBus::Subscription<fl::events::SimulationAutoplayToggleRequested> autoplay_toggle_sub_{
      session_bus_.subscribe<fl::events::SimulationAutoplayToggleRequested>(
          [this](const auto&) {
            if (objectives_) objectives_->bus().emit(fl::events::StoryEvent{
                fl::events::AutoplayRequested{!objectives_->autoplay_enabled()}});
            else beat_scheduler_.toggle_autoplay();
          })};

  // ---- internal helpers ----
  void _create_initial_accounts();
  void sync_origin_auto_progressions();
  void bootstrap_logs();
};

} // namespace fl
