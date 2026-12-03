// combatant_component.hpp
#pragma once
#include <entt/entity/registry.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/dom/elements.hpp>

namespace fl::widgets {

class Combatant : public ftxui::ComponentBase {
public:
  Combatant(const entt::registry& reg_, entt::entity entity_, bool render_uwu = false,
            bool active = false, bool compact = false);
  ftxui::Element Render() override;

private:
  const entt::registry& reg;
  entt::entity entity;
  bool render_uwu_;
  bool active_;
  bool compact_;
};

} // namespace fl::widgets
