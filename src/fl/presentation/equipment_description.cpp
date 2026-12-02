#include "fl/presentation/equipment_description.hpp"

#include <string>
#include <vector>
#include <fmt/format.h>

namespace fl::presentation {
std::string equipment_modifier_text(const fl::ecs::components::Equipment& equipment) {
  std::vector<std::string> modifiers;
  if (equipment.attack() != 0) modifiers.push_back(fmt::format("+{} Atk", equipment.attack()));
  if (equipment.armor() != 0) modifiers.push_back(fmt::format("+{} Arm", equipment.armor()));
  if (equipment.max_hp() != 0) modifiers.push_back(fmt::format("+{} HP", equipment.max_hp()));
  const auto& r = equipment.resistances();
  if (r.physical != 0) modifiers.push_back(fmt::format("+{}% Phys", r.physical));
  if (r.magical != 0) modifiers.push_back(fmt::format("+{}% Mag", r.magical));
  if (r.fire != 0) modifiers.push_back(fmt::format("+{}% Fire", r.fire));
  if (r.ice != 0) modifiers.push_back(fmt::format("+{}% Ice", r.ice));
  if (r.lightning != 0) modifiers.push_back(fmt::format("+{}% Lit", r.lightning));
  std::string result;
  for (std::size_t i = 0; i < modifiers.size(); ++i) {
    if (i != 0) result += " ";
    result += modifiers[i];
  }
  return result;
}


std::string equipment_log_markup(const fl::ecs::components::Equipment& equipment) {
  const auto modifiers = equipment_modifier_text(equipment);
  auto result = fmt::format("[palette_{}]({})", equipment.palette_index(), equipment.name());
  if (!modifiers.empty()) result += " ([hint](" + modifiers + "))";
  return result;
}
} // namespace fl::presentation
