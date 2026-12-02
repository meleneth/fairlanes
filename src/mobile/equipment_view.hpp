#pragma once
#include "management_layout.hpp"
#include <cstddef>
#include <string_view>
#include <vector>
#include <entt/entity/entity.hpp>
#include "fl/loot/equipment_slot.hpp"
struct SDL_Renderer;
namespace fl::context { struct AccountReadCtx; }
namespace fl::primitives { struct PartyData; }
namespace fl::mobile {
std::vector<entt::entity> matching_equipment(const fl::context::AccountReadCtx& account,
    const fl::primitives::PartyData& party, fl::loot::EquipmentSlot slot);
void draw_equipment(SDL_Renderer* renderer, const fl::context::AccountReadCtx& account,
    entt::entity member, fl::loot::EquipmentSlot slot,
    const std::vector<entt::entity>& items, std::size_t page, std::string_view feedback, const ManagementLayout&);
}
