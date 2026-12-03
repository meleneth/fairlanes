#pragma once

#include <functional>
#include <optional>

#include <entt/entity/registry.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "fl/primitives/party_data.hpp"
#include "fl/skills/skill.hpp"
#include "fl/presentation/session_context.hpp"

namespace fl::widgets {

class PlayerDetailsPane : public ftxui::ComponentBase {
public:
  using InventorySelected = std::function<void(entt::entity)>;
  using SkillSelected = std::function<void(std::optional<fl::skills::SkillKey>)>;

  PlayerDetailsPane(const entt::registry& reg, const fl::primitives::PartyData& party,
                    InventorySelected on_inventory_selected = {},
                    SkillSelected on_skill_selected = {},
                    fl::presentation::PartyInteraction events = {});

  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

  void set_focused(bool focused);

private:
  const entt::registry& reg_;
  const fl::primitives::PartyData& party_;
  InventorySelected on_inventory_selected_;
  SkillSelected on_skill_selected_;
  int cursor_{0};
  int selection_cursor_{0};
  int scroll_cursor_{0};
  bool focused_{false};
  fl::presentation::PartyIntents intents_;
  fl::events::PartyBus::Subscription<fl::events::SkillDropResolved> skill_drop_outcome_;

  void notify_skill_selection();
};

} // namespace fl::widgets
