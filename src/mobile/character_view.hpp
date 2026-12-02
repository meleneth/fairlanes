#pragma once
#include "management_layout.hpp"
#include <entt/entity/fwd.hpp>
#include <string_view>
struct SDL_Renderer;
namespace fl::context { struct AccountCtx; }
namespace fl::mobile {
void draw_character(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
                    entt::entity entity, const ManagementLayout&, std::string_view feedback = {});
}
