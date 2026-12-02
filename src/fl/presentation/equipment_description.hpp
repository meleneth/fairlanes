#pragma once
#include <string>
#include "fl/ecs/components/equipment.hpp"

namespace fl::presentation {
std::string equipment_modifier_text(const fl::ecs::components::Equipment& equipment);
std::string equipment_log_markup(const fl::ecs::components::Equipment& equipment);
} // namespace fl::presentation
