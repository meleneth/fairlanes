#pragma once
#include "fl/widgets/fancy_log.hpp"
#include <unordered_map>

#include <cstddef>
#include <memory>

#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "fl/presentation/session_context.hpp"

namespace fl::widgets {

class FarmingChoiceView;
class InventoryList;
class PlayerDetailsPane;
struct BattleRenderBudget;
struct PartyViewLayout;

class PartyView : public ftxui::ComponentBase {
public:
  PartyView(fl::context::AccountReadCtx context, std::size_t party_index,
            fl::presentation::PartyInteraction events = {});

  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

private:
  FancyLog& log_view(const fl::presentation::CombatLog& model) {
    auto& view = log_views_[&model];
    if (!view) view = std::make_unique<FancyLog>(model);
    return *view;
  }
  std::unordered_map<const fl::presentation::CombatLog*, std::unique_ptr<FancyLog>> log_views_;

  enum class FocusPane { inventory, player_details, party_log };

  ftxui::Element render_party(const PartyViewLayout& layout, const BattleRenderBudget& budget);
  void set_focus(FocusPane focus);

  fl::context::AccountReadCtx ctx_;
  std::size_t party_index_{0};
  std::shared_ptr<FarmingChoiceView> farming_choice_;
  std::shared_ptr<InventoryList> inventory_list_;
  std::shared_ptr<PlayerDetailsPane> player_details_;
  FocusPane focus_{FocusPane::inventory};
};

} // namespace fl::widgets
