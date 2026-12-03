#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "fl/widgets/party_battle_screen.hpp"
#include "regression_recording.hpp"

TEST_CASE("Rendering the combat view does not consume gameplay randomness",
          "[regression][presentation]") {
  const auto rendered = completed_recording(1, [](fl::context::AccountCtx account) {
    return [view = ftxui::Make<fl::widgets::PartyBattleScreen>(fl::context::AccountReadCtx{account.reg(), account.account_data()}, 0)] {
      (void)view->Render();
    };
  });
  REQUIRE(completed_recording(1).at("events") == rendered.at("events"));
}
