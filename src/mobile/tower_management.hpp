#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include "fl/presentation/session_context.hpp"
#include "navigation.hpp"

namespace fl::mobile {
class TowerManagement {
public:
  std::size_t tower = 0;
  int floor = 1;
  std::string feedback;

  void resolve(const fl::events::TowerSelectionResolved& event) {
    if (event.biome_id != fl::primitives::PartyData::kOriginBiomeIds[tower] || event.floor != floor)
      return;
    feedback = !event.accepted ? "Destination rejected." :
        event.queued ? "Queued for next encounter." : "Destination selected.";
  }

  bool handle(Action action, const fl::context::AccountReadCtx& account,
              std::size_t selected, const fl::presentation::PartyIntents& intents,
              Navigation& navigation) {
    const auto& parties = account.account_data().parties();
    switch (action.kind) {
    case ActionKind::OpenTowers:
      if (selected < parties.size()) {
        tower = 0;
        floor = 1;
        const auto route = parties[selected].tower_route();
        if (route) {
          const auto& ids = fl::primitives::PartyData::kOriginBiomeIds;
          const auto it = std::find(ids.begin(), ids.end(), route->biome_id);
          if (it != ids.end()) tower = static_cast<std::size_t>(it - ids.begin());
          floor = route->floor;
        }
        feedback.clear();
        navigation.open<Screen::Towers>();
      }
      return true;
    case ActionKind::ChooseTower:
      if (selected < parties.size()) {
        const auto biome = fl::primitives::PartyData::kOriginBiomeIds[action.party];
        if (parties[selected].biome_unlocked(biome)) {
          tower = action.party;
          floor = parties[selected].latest_tower_floor(biome);
          feedback.clear();
        }
      }
      return true;
    case ActionKind::FloorMinus: floor = std::max(1, floor - 1); return true;
    case ActionKind::FloorFirst: floor = 1; return true;
    case ActionKind::FloorPlus:
    case ActionKind::FloorLatest:
      if (selected < parties.size()) {
        const int latest = parties[selected].latest_tower_floor(
            fl::primitives::PartyData::kOriginBiomeIds[tower]);
        floor = std::max(1, action.kind == ActionKind::FloorLatest ? latest :
            std::min(latest, floor + 1));
      }
      return true;
    case ActionKind::ConfirmTower:
      if (selected < parties.size()) {
        intents.publish(fl::events::TowerSelectionRequested{
            std::string{fl::primitives::PartyData::kOriginBiomeIds[tower]}, floor});
      }
      return true;
    default: return false;
    }
  }
};
}
