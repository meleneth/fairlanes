#pragma once
#include "fl/widgets/fancy_log.hpp"
#include <unordered_map>
#include <unordered_map>
#include "fl/widgets/fancy_log.hpp"

// AccountBattleView

#include <cstddef>
#include <memory>

#include <entt/entity/registry.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "fl/context.hpp"

namespace fl::widgets {
using fl::context::AccountCtx;

class FarmingChoiceView;

class AccountBattleView : public ftxui::ComponentBase {
public:
  AccountBattleView(AccountCtx context);
  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;
  ~AccountBattleView() override = default;

private:
  FancyLog& log_view(fl::presentation::CombatLog& model) {
    auto& view = log_views_[&model];
    if (!view) view = std::make_unique<FancyLog>(model);
    return *view;
  }
  std::unordered_map<fl::presentation::CombatLog*, std::unique_ptr<FancyLog>> log_views_;

  FancyLog& log_view(fl::presentation::CombatLog& model) {
    auto& view = log_views_[&model];
    if (!view) view = std::make_unique<FancyLog>(model);
    return *view;
  }
  std::unordered_map<fl::presentation::CombatLog*, std::unique_ptr<FancyLog>> log_views_;
  ftxui::Component body_{nullptr};
  AccountCtx ctx_;
  int focused_log_{0};
  std::shared_ptr<FarmingChoiceView> farming_choice_;
  std::size_t farming_choice_party_index_{static_cast<std::size_t>(-1)};
};

} // namespace fl::widgets
