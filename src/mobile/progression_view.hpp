#pragma once
#include "management_layout.hpp"
#include "story_layout.hpp"
#include <optional>
#include <vector>
#include <string>
#include <string_view>
#include <entt/entity/entity.hpp>
#include "fl/skills/skill.hpp"
struct SDL_Renderer;
namespace fl::context { struct AccountCtx; }
namespace fl::primitives { class ObjectiveSystem; }
namespace fl::mobile {
struct StoryState {
  std::string dialogue;
  std::string node;
  std::size_t page{};
};
std::vector<fl::skills::SkillKey> known_skills(const fl::context::AccountCtx&, entt::entity);
bool change_skill(const fl::context::AccountCtx&, entt::entity, fl::skills::SkillKey, bool equip);
void draw_skills(SDL_Renderer*, const fl::context::AccountCtx&, entt::entity,
                 const std::vector<fl::skills::SkillKey>&, std::size_t,
                 std::optional<fl::skills::SkillKey>, std::string_view, const ManagementLayout&);
bool open_dialogue(StoryState&, const fl::primitives::ObjectiveSystem&, std::string_view);
std::size_t dialogue_count(const StoryState&);
bool choose_dialogue(StoryState&, fl::primitives::ObjectiveSystem&, std::size_t);
std::vector<std::string> recruitment_ids(const fl::primitives::ObjectiveSystem&);
std::size_t objective_count(const fl::primitives::ObjectiveSystem&);
void claim_recruitment(fl::primitives::ObjectiveSystem&, std::string_view);
void draw_village(SDL_Renderer*, const fl::primitives::ObjectiveSystem&, const StoryLayout&);
void draw_dialogue(SDL_Renderer*, const StoryState&, const StoryLayout&);
void draw_recruitment(SDL_Renderer*, const fl::primitives::ObjectiveSystem&,
                      const std::vector<std::string>&, std::size_t, const StoryLayout&);
void draw_objectives(SDL_Renderer*, const fl::primitives::ObjectiveSystem&, std::size_t, const StoryLayout&);
}
