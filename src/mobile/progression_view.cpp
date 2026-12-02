#include "progression_view.hpp"
#include "widgets.hpp"
#include "paged_controls.hpp"
#include "fl/context.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/primitives/member_data.hpp"
#include "fl/primitives/account_data.hpp"
#include "fl/primitives/objective_system.hpp"
#include "fl/skills/skill_definition.hpp"
#include "fl/widgets/tower_route_label.hpp"
#include <algorithm>
#include <entt/entity/registry.hpp>

namespace fl::mobile {
namespace {
using fl::ecs::components::PartyMember;
using fl::primitives::ObjectiveSystem;
namespace story = fl::story::generated_content;
const PartyMember* member(const fl::context::AccountCtx& account, entt::entity entity) {
  return account.reg().valid(entity) ? account.reg().try_get<PartyMember>(entity) : nullptr;
}
void clear(SDL_Renderer* renderer, std::string_view title) {
  SDL_SetRenderDrawColor(renderer, 17, 26, 34, 255);
  SDL_RenderClear(renderer);
  label(renderer, 8, 12, title);
}
void paragraph(SDL_Renderer* renderer, float y, std::string_view value, std::size_t lines) {
  for (std::size_t i = 0; i < lines && !value.empty(); ++i) {
    const auto count = std::min<std::size_t>(43, value.size());
    auto end = count;
    if (count < value.size()) {
      const auto space = value.substr(0, count).find_last_of(' ');
      if (space != std::string_view::npos && space != 0) end = space;
    }
    label(renderer, 8, y, value.substr(0, end));
    value.remove_prefix(end);
    while (!value.empty() && value.front() == ' ') value.remove_prefix(1);
    y += 13;
  }
}
void pages(SDL_Renderer* renderer, std::size_t page, std::size_t size, std::size_t count) {
  button(renderer, previous_page_button, "Previous", false, page > 0);
  button(renderer, next_page_button, "Next", false, (page + 1) * size < count);
  label(renderer, 132, 536, "Page " + std::to_string(page + 1));
}
const auto* node_for(const StoryState& state) {
  const auto* dialogue = story::find_dialogue(state.dialogue);
  return dialogue ? story::find_node(*dialogue, state.node) : nullptr;
}
}
std::vector<fl::skills::SkillKey> known_skills(const fl::context::AccountCtx& account, entt::entity entity) {
  const auto* m = member(account, entity);
  if (!m) return {};
  const auto skills = m->member_data().grimoire().known_skills();
  return {skills.begin(), skills.end()};
}
bool change_skill(const fl::context::AccountCtx& account, entt::entity entity,
                  fl::skills::SkillKey skill, bool equip) {
  if (!account.reg().valid(entity)) return false;
  auto* m = account.reg().try_get<PartyMember>(entity);
  if (!m || !m->can_equip_skill(skill)) return false;
  if (equip) return m->equip_known_skill(skill);
  // Observe owns the reserved slot; ordinary unequip retains learned history.
  if (skill.base == fl::skills::SkillId::Observe) return false;
  return m->closet().unequip_skill(skill);
}
void draw_skills(SDL_Renderer* renderer, const fl::context::AccountCtx& account,
                 entt::entity entity, const std::vector<fl::skills::SkillKey>& skills,
                 std::size_t page, std::optional<fl::skills::SkillKey> selection,
                 std::string_view feedback, const ManagementLayout& c) {
  const auto summary=c.skills.summary;
  SDL_SetRenderDrawColor(renderer,17,26,34,255);
  SDL_RenderClear(renderer);
  label(renderer,summary.x,summary.y,"GRIMOIRE");
  button(renderer, c.skills.back, "Back to character");
  const auto* m = member(account, entity);
  if (!m) {  return; }
  label(renderer, summary.x, summary.y+24, m->member_data().name().substr(0, 42));
  const auto& closet = m->closet();
  const auto equipped = std::count_if(closet.skill_slots.begin(), closet.skill_slots.end(),
                                      [](const auto& slot) { return slot.has_value(); });
  label(renderer, summary.x, summary.y+40, "Equipped " + std::to_string(equipped) + "/" +
      std::to_string(closet.skill_slots.size()) + " | Learned " + std::to_string(skills.size()));
  for (std::size_t i = 0; i < skill_page_size && page * skill_page_size + i < skills.size(); ++i) {
    const auto skill = skills[page * skill_page_size + i];
    const auto bounds = c.learned[i];
    button(renderer, bounds, fl::skills::display_name(skill).substr(0, 40), selection == skill);
    label(renderer, bounds.x+6, bounds.y + 23, closet.has_equipped_skill(skill) ? "Equipped" : "Learned");
  }
  if (selection && m->can_equip_skill(*selection)) {
    const auto& def = fl::skills::definition(*selection);
    auto details=c.skills.details;
    details.h=std::max(0.0F,details.h-14);
    bounded_paragraph(renderer, details, std::string(def.description) + " " + fl::skills::describe_resource_policy(def.resources));
    const bool worn = closet.has_equipped_skill(*selection);
    button(renderer, c.equip, "Equip", false, !worn &&
        (selection->base == fl::skills::SkillId::Observe || closet.has_open_skill_slot()));
    button(renderer, c.unequip, "Unequip", false, worn &&
        selection->base != fl::skills::SkillId::Observe);
  }
  if (!feedback.empty()) bounded_paragraph(renderer, {c.skills.details.x,c.skills.details.y+c.skills.details.h-14,c.skills.details.w,14}, feedback);
  draw_paged_controls(renderer,c.skill_pages,page,skill_page_size,skills.size());
  
}
bool open_dialogue(StoryState& state, const ObjectiveSystem& objectives, std::string_view id) {
  const auto* dialogue = story::find_dialogue(id);
  if (!dialogue || !objectives.can_talk(id)) return false;
  state.dialogue = id;
  state.node = dialogue->start_node;
  state.page = 0;
  return true;
}
std::size_t dialogue_count(const StoryState& state) {
  const auto* node = node_for(state);
  return node ? node->choices.size() : 0;
}
bool choose_dialogue(StoryState& state, ObjectiveSystem& objectives, std::size_t index) {
  const auto* node = node_for(state);
  if (!node || index >= node->choices.size() || !objectives.can_talk(state.dialogue)) return false;
  const auto& choice = node->choices[index];
  if (!choice.event_id.empty()) objectives.emit(choice.event_id);
  if (choice.next_node == "exit") return false;
  state.node = choice.next_node;
  state.page = 0;
  return true;
}
std::vector<std::string> recruitment_ids(const ObjectiveSystem& objectives) {
  std::vector<std::string> ids;
  for (const auto& entry : objectives.recruitment_opportunities())
    if (entry.state != fl::primitives::RecruitmentOpportunityState::Locked) ids.push_back(entry.id);
  return ids;
}
std::size_t objective_count(const ObjectiveSystem& objectives) {
  return static_cast<std::size_t>(std::count_if(story::kObjectives.begin(), story::kObjectives.end(),
    [&](const auto& entry) { return objectives.active(entry.id) || objectives.completed(entry.id); }));
}
void claim_recruitment(ObjectiveSystem& objectives, std::string_view id) {
  const auto& entries = objectives.recruitment_opportunities();
  const auto it = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return entry.id == id; });
  if (it != entries.end() && it->state == fl::primitives::RecruitmentOpportunityState::Available)
    objectives.request_recruitment(id);
}
void draw_village(SDL_Renderer* renderer, const ObjectiveSystem& objectives) {
  clear(renderer, "VILLAGE");
  label(renderer, 8, 36, "Darrin-marks: " + std::to_string(objectives.darrin_marks()));
  button(renderer, village_pub, "Speak to the angry fellow", false, objectives.can_talk("angry_fellow"));
  button(renderer, village_shop, "Buy Village Guard Hide (10)", false, objectives.can_buy_village_guard_hide());
  button(renderer, village_volunteer, "Speak to volunteer", false, objectives.can_talk("second_volunteer"));
  button(renderer, village_recruit, "Recruitment board");
  button(renderer, village_objectives, "Story objectives");
  button(renderer, back_button, "Back to combat");
  
}
void draw_dialogue(SDL_Renderer* renderer, const StoryState& state) {
  clear(renderer, "DIALOGUE");
  const auto* node = node_for(state);
  if (node) {
    label(renderer, 8, 28, node->speaker);
    paragraph(renderer, 44, node->text, 4);
    for (std::size_t i = 0; i < story_page_size && state.page * story_page_size + i < node->choices.size(); ++i) {
      const auto bounds = story_row(i);
      fill(renderer, bounds, {40, 70, 85});
      paragraph(renderer, bounds.y + 8, node->choices[state.page * story_page_size + i].label, 4);
    }
    pages(renderer, state.page, story_page_size, node->choices.size());
  }
  button(renderer, back_button, "Back to village");
  
}
void draw_recruitment(SDL_Renderer* renderer, const ObjectiveSystem& objectives,
                      const std::vector<std::string>& ids, std::size_t page) {
  clear(renderer, "RECRUITMENT BOARD");
  if (ids.empty()) label(renderer, 8, 50, "No recruitment opportunities yet.");
  const auto& entries = objectives.recruitment_opportunities();
  for (std::size_t i = 0; i < story_page_size && page * story_page_size + i < ids.size(); ++i) {
    const auto& id = ids[page * story_page_size + i];
    const auto it = std::find_if(entries.begin(), entries.end(), [&](const auto& entry) { return entry.id == id; });
    if (it == entries.end()) continue;
    const auto bounds = story_row(i);
    const bool available = it->state == fl::primitives::RecruitmentOpportunityState::Available;
    button(renderer, bounds, "Party " + std::to_string(it->destination_party + 1), false, available);
    label(renderer, 14, bounds.y + 25, it->floor > 0 ?
        std::string(fl::widgets::tower_biome_label(it->biome_id)) + " floor " + std::to_string(it->floor) :
        "Party 4 roster completion");
    label(renderer, 14, bounds.y + 42, available ? "Tap to recruit" : "Claimed");
  }
  pages(renderer, page, story_page_size, ids.size());
  button(renderer, back_button, "Back to village");
  
}
void draw_objectives(SDL_Renderer* renderer, const ObjectiveSystem& objectives, std::size_t page) {
  clear(renderer, "STORY OBJECTIVES");
  std::size_t index = 0;
  std::size_t shown = 0;
  for (const auto& objective : story::kObjectives) {
    const bool done = objectives.completed(objective.id);
    if (!done && !objectives.active(objective.id)) continue;
    if (index++ < page * story_page_size) continue;
    if (shown == story_page_size) break;
    const auto bounds = story_row(shown++);
    fill(renderer, bounds, {30, 43, 55});
    label(renderer, 8, bounds.y + 4, std::string(done ? "[done] " : "[active] ") + std::string(objective.title));
    paragraph(renderer, bounds.y + 18, objective.description, 3);
  }
  if (!shown) label(renderer, 8, 50, "No objectives revealed yet.");
  pages(renderer, page, story_page_size, objective_count(objectives));
  button(renderer, back_button, "Back to village");
  
}
}
