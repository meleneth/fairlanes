#pragma once
#include "management_layout.hpp"
#include <entt/entity/fwd.hpp>
#include <string_view>
struct SDL_Renderer;
namespace fl::context { struct AccountReadCtx; }
namespace fl::mobile {
void draw_character(SDL_Renderer* renderer, const fl::context::AccountReadCtx& account,
                    entt::entity entity, const ManagementLayout&, std::string_view feedback = {});
}
