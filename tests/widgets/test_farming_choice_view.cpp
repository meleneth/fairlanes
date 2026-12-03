#include <catch2/catch_test_macros.hpp>

#include "fl/fsm/party_loop.hpp"
#include "fl/grand_central.hpp"
#include "fl/primitives/encounter_mode.hpp"
#include "fl/primitives/farming_plan.hpp"
#include "fl/widgets/farming_choice_view.hpp"

TEST_CASE("Farming choice is applied once after grimoire discipline selection",
          "[farming][start-flow]") {
  fl::GrandCentral gc{1, 1, 1};
  auto account_ctx = gc.account_context(0);
  auto party_ctx = account_ctx.party_context(0);
  auto& party = party_ctx.party_data();

  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  party.select_grimoire_discipline(fl::primitives::GrimoireDiscipline::Wisdom);
  REQUIRE(party.needs_farm_focus_choice());

  fl::fsm::PartyLoop::Ops::enter_farming(party_ctx);
  REQUIRE_FALSE(party.has_encounter());

  fl::widgets::FarmingChoiceView choice{party, fl::primitives::GrimoireDiscipline::Wisdom, fl::presentation::PartyIntents{party.party_bus()}};
  REQUIRE(choice.OnEvent(ftxui::Event::Character("2")));
  REQUIRE_FALSE(party.needs_farm_focus_choice());
  REQUIRE(party.farming_plan().discipline == fl::primitives::GrimoireDiscipline::Wisdom);
  REQUIRE(party.farming_plan().focus == fl::primitives::FarmFocus::Cunning);
  REQUIRE(party.farming_plan().reward_class == fl::primitives::FarmRewardClass::CrossDiscipline);

  REQUIRE_FALSE(choice.OnEvent(ftxui::Event::Character("5")));
  REQUIRE(party.farming_plan().focus == fl::primitives::FarmFocus::Cunning);

  fl::fsm::PartyLoop::Ops::enter_farming(party_ctx);
  REQUIRE(party.has_encounter());
}

TEST_CASE("Guided progression control preselects the recommendation",
          "[farming][control][widget]") {
  fl::GrandCentral gc{1, 1, 1};
  auto party_ctx = gc.account_context(0).party_context(0);
  auto& party = party_ctx.party_data();

  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  party.select_grimoire_discipline(fl::primitives::GrimoireDiscipline::Wisdom);
  party.set_progression_control_mode(fl::primitives::ProgressionControlMode::Guided);

  fl::widgets::FarmingChoiceView choice{party, fl::primitives::GrimoireDiscipline::Wisdom, fl::presentation::PartyIntents{party.party_bus()}};

  REQUIRE(choice.state().selected_focus() == fl::primitives::FarmFocus::Wisdom);
  REQUIRE(choice.OnEvent(ftxui::Event::Character("2")));
  REQUIRE(party.farming_plan().focus == fl::primitives::FarmFocus::Cunning);
  REQUIRE(party.farming_plan().reward_class == fl::primitives::FarmRewardClass::CrossDiscipline);
}

TEST_CASE("Previous farm focus is exposed for full-control display", "[farming][control]") {
  fl::GrandCentral gc{1, 1, 1};
  auto party_ctx = gc.account_context(0).party_context(0);
  auto& party = party_ctx.party_data();

  party.set_encounter_mode(fl::primitives::EncounterMode::HeroesJourney);
  party.select_grimoire_discipline(fl::primitives::GrimoireDiscipline::Brawn);
  party.select_farming_plan(fl::primitives::GrimoireDiscipline::Brawn,
                            fl::primitives::FarmFocus::Gear);
  party.select_farming_plan(fl::primitives::GrimoireDiscipline::Brawn,
                            fl::primitives::FarmFocus::Cunning);

  party.set_progression_control_mode(fl::primitives::ProgressionControlMode::Manual);
  fl::widgets::FarmingChoiceView choice{party, fl::primitives::GrimoireDiscipline::Brawn, fl::presentation::PartyIntents{party.party_bus()}};
  REQUIRE(choice.state().selected_focus() == fl::primitives::FarmFocus::Gear);
}
