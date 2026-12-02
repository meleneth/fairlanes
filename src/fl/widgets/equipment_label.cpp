#include "equipment_label.hpp"

#include <string>
#include <vector>

#include <fmt/format.h>

#include "fl/lospec500.hpp"
#include "fl/presentation/equipment_description.hpp"

namespace fl::widgets {

std::string equipment_modifier_text(const fl::ecs::components::Equipment& equipment) {
  return fl::presentation::equipment_modifier_text(equipment);
}

ftxui::Element equipment_name_label(const fl::ecs::components::Equipment& equipment) {
  auto elements = ftxui::Elements{ftxui::text(std::string(equipment.name())) |
                                  fl::lospec500::at(equipment.palette_index())};
  const auto modifiers = equipment_modifier_text(equipment);
  if (!modifiers.empty()) elements.push_back(ftxui::text(" (" + modifiers + ")") | ftxui::dim);
  return ftxui::hbox(std::move(elements));
}

ftxui::Element equipment_inventory_label(const fl::ecs::components::Equipment& equipment) {
  return ftxui::hbox({
      equipment_name_label(equipment),
      ftxui::text(" [") | ftxui::dim,
      ftxui::text(std::string(fl::ecs::components::to_string(equipment.slot()))) | ftxui::dim,
      ftxui::text("]") | ftxui::dim,
  });
}

} // namespace fl::widgets
