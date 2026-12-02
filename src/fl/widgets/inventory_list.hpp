#pragma once

#include <optional>
#include <vector>

#include <entt/entity/registry.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "fl/loot/equipment_slot.hpp"
#include "fl/presentation/session_context.hpp"
#include "fl/primitives/party_data.hpp"
#include "fl/skills/skill.hpp"

namespace fl::widgets {

class InventoryList : public ftxui::ComponentBase {
public:
  InventoryList(const entt::registry& reg, const fl::primitives::PartyData& party,
                fl::presentation::PartyIntents intents);

  bool OnEvent(ftxui::Event event) override;
  ftxui::Element Render() override;

  void set_focused(bool focused) noexcept;
  void show_equipment_slots(entt::entity member) noexcept;
  void show_skill_information(fl::skills::SkillKey skill) noexcept;
  void hide_skill_information() noexcept;

private:
  enum class Mode { party_inventory, equipment_slots, filtered_items, skill_information };

  [[nodiscard]] std::vector<entt::entity> filtered_items() const;
  [[nodiscard]] fl::loot::EquipmentSlot selected_slot() const noexcept;
  [[nodiscard]] bool selected_member_is_valid() const;
  ftxui::Element render_party_inventory();
  ftxui::Element render_equipment_slots();
  ftxui::Element render_filtered_items();
  ftxui::Element render_skill_information();

  const entt::registry& reg_;
  const fl::primitives::PartyData& party_;
  fl::presentation::PartyIntents intents_;
  Mode mode_{Mode::party_inventory};
  entt::entity selected_member_{entt::null};
  std::optional<fl::skills::SkillKey> selected_skill_;
  int item_cursor_{0};
  int slot_cursor_{0};
  bool focused_{false};
};

} // namespace fl::widgets
