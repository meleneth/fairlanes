#pragma once
#include "fl/presentation/combat_log.hpp"

#include <cstddef>
#include <deque>
#include <functional>
#include <string_view>

#include "fl/primitives/account_data.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/presentation/session_context.hpp"
#include "fl/events/raid_bus.hpp"

namespace fl::widgets {



class UiCommandController {
public:
  using ShowAccountView = std::function<void(std::size_t account_index)>;
  using ShowPartyView = std::function<void(std::size_t account_index, std::size_t party_index)>;
  using ShowEffectGallery = std::function<void()>;
  using AccountSelected = std::function<void(std::size_t account_index, std::size_t party_index)>;

  explicit UiCommandController(std::deque<fl::primitives::AccountData>& accounts,
                               fl::presentation::CombatLog& output_log, const fl::primitives::WorldClock& world_clock,
                               const entt::registry* registry = nullptr,
                               fl::presentation::RateIntents rate = {},
                               fl::presentation::RateOutcomes rate_outcomes = {});

  void set_show_account_view(ShowAccountView callback);
  void set_show_party_view(ShowPartyView callback);
  void set_show_effect_gallery(ShowEffectGallery callback);
  void set_show_libram(ShowEffectGallery callback);
  void set_show_bestiary(ShowEffectGallery callback);
  void set_account_selected(AccountSelected callback);
  void set_start_sandbox(ShowEffectGallery callback);

  void handle(std::string_view command);

  [[nodiscard]] std::size_t account_index() const noexcept;
  [[nodiscard]] std::size_t party_index() const noexcept;

  void adjust_overdrive(int delta);
  void select_account_relative(int delta);
  void select_party_relative(int delta);

private:
  void show_help(std::string_view topic = {});
  void show_account_view();
  void show_party_view();
  void show_effect_gallery();
  void list_accounts();
  void list_parties();
  void debug_party();
  void request_visitor();
  void set_overdrive(std::string_view multiplier);
  void select_account(std::size_t account_index);
  void select_party(std::size_t party_index);
  void write(std::string_view line);
  void bind_selected_events();

  std::deque<fl::primitives::AccountData>* accounts_{nullptr};
  fl::presentation::CombatLog* output_log_{nullptr};
  const fl::primitives::WorldClock* world_clock_{};
  const entt::registry* registry_{};
  fl::presentation::RateIntents rate_;
  fl::events::SessionBus::Subscription<fl::events::SimulationRateApplied> rate_outcome_;
  std::size_t account_index_{0};
  std::size_t party_index_{0};

  ShowAccountView show_account_view_;
  ShowPartyView show_party_view_;
  ShowEffectGallery show_effect_gallery_;
  ShowEffectGallery show_libram_;
  ShowEffectGallery show_bestiary_;
  AccountSelected account_selected_;
  ShowEffectGallery start_sandbox_;
  fl::presentation::PartyIntents tower_intents_;
  std::optional<fl::events::TowerSelectionRequested> pending_tower_;
  fl::events::EventPublisher<fl::events::RaidBus, fl::events::RaidSpawnRequested> raid_intents_;
  fl::events::RaidBus::Subscription<fl::events::RaidSpawnResolved> raid_outcome_;
  fl::events::PartyBus::Subscription<fl::events::TowerSelectionResolved> tower_outcome_;
};

} // namespace fl::widgets
