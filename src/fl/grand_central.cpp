#include "fl/presentation/combat_visual_events.hpp"
#include "fl/ecs/components/visual_effects.hpp"
#include "fl/presentation/combat_animation_timeline.hpp"
#include "grand_central.hpp"

#include <array>
#include <deque>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "fl/tracy_shim.hpp"
#include <entt/entity/registry.hpp>

// #include "fl/assert.hpp"
#include "fl/context.hpp"
#include "fl/ecs/components/combat_affinity.hpp"
#include "fl/ecs/components/is_account.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/stats.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/ecs/systems/special_festival_event.hpp"
#include "fl/ecs/systems/consumable_system.hpp"
#include "fl/ecs/systems/visual_resolver.hpp"
#include "fl/monsters/register_monsters.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/fancy_log_sink.hpp"
#include "fl/primitives/hero_names.hpp"
#include "fl/primitives/logging.hpp"
#include "fl/primitives/member_data.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/primitives/party_names.hpp"
#include "fl/primitives/random_hub.hpp"
#include "fl/presentation/combat_log.hpp"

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
    account_data.bind_manual_raid_requests(account_context(account_data));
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
        const auto member = party_data.recruit_member(hero_names[player_index]);
        if (!story_mode_ && !record_progress_ && member != entt::null) {
          using fl::primitives::CombatAffinity;
          constexpr std::array affinities{CombatAffinity::Cloth, CombatAffinity::Leather,
                                          CombatAffinity::Plate};
          auto stream = rng_.stream("chaos.initial_armor_affinity");
          const auto index = static_cast<std::size_t>(
              stream.random_index(static_cast<int>(affinities.size())));
          reg_.get<fl::ecs::components::ActiveCombatAffinity>(member).value = affinities[index];
        }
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

fl::context::AccountCtx GrandCentral::account_context(std::size_t idx) {
  return fl::context::AccountCtx{reg_, rng_, accounts_.at(idx)};
}

fl::context::AccountCtx GrandCentral::account_context(fl::primitives::AccountData& account) {
  return fl::context::AccountCtx{reg_, rng_, account};
}

void GrandCentral::advance_beat() {
  advance_beat({});
}

bool GrandCentral::advance_beat(const std::function<bool()>& after_beat) {
  std::scoped_lock lock(frame_mutex_);
  world_clock_.advance_beat();
  auto& decal_clock=reg_.ctx().contains<fl::ecs::components::DecalClock>()
      ? reg_.ctx().get<fl::ecs::components::DecalClock>()
      : reg_.ctx().emplace<fl::ecs::components::DecalClock>();
  decal_clock.now=seerin::uWu{
      static_cast<int64_t>(world_clock_.elapsed_beats())*seerin::UWU_PER_BEAT.v};
  if(auto* journal=reg_.ctx().find<fl::presentation::CombatVisualEvents>())
    journal->begin_beat(world_clock_.elapsed_beats());
  fl::ecs::systems::ConsumableSystem::expire_timed_buffs(reg_, world_clock_.elapsed_beats());
  gc_beat_bus_.emit(seerin::Beat{});
  if(auto* timeline=reg_.ctx().find<fl::presentation::CombatAnimationTimeline>())
    timeline->drain(reg_,world_clock_.elapsed_beats());
  resolve_visuals_for_render();
  return !after_beat || after_beat();
}

void GrandCentral::bootstrap_logs() {

  logger_.info("[player_name](GrandCentral) online.");
  logger_.debug("Debug: registry currently empty.");
  logger_.warn("No encounters loaded yet.");
}

void GrandCentral::innervate_event_system(bool enable_visitors) {
  if(!reg_.ctx().contains<fl::ecs::components::DecalClock>())
    reg_.ctx().emplace<fl::ecs::components::DecalClock>();
  if(!reg_.ctx().contains<fl::presentation::CombatVisualEvents>())
    reg_.ctx().emplace<fl::presentation::CombatVisualEvents>();
  if(!reg_.ctx().contains<fl::presentation::CombatAnimationTimeline>())
    reg_.ctx().emplace<fl::presentation::CombatAnimationTimeline>();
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
