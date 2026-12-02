#pragma once
#include "management_layout.hpp"

namespace fl::mobile {
inline constexpr std::array village_actions{ActionKind::OpenPub, ActionKind::BuyGear,
    ActionKind::OpenVolunteer, ActionKind::OpenRecruitment, ActionKind::OpenObjectives};
struct StoryListLayout {
  std::array<Rect, story_page_size> rows{};
  PageRegions pages{};
  Rect back{};
};
struct StoryLayout {
  generated::VillageRegions village{};
  generated::DialogueRegions dialogue{};
  generated::RecruitmentRegions recruitment{};
  generated::ObjectivesRegions objectives{};
  std::array<Rect, village_actions.size()> commands{};
  StoryListLayout choices{}, recruits{}, goals{};
};
constexpr StoryListLayout compose_story_list(Rect items, Rect pages, Rect back) {
  return {list_rows<story_page_size>(items), page_regions(pages), back};
}
constexpr StoryLayout compose_story(Rect canvas) {
  StoryLayout out;
  const auto root = inset(canvas, theme::screen_padding);
  const bool wide = canvas.w > canvas.h;
  out.village = wide ? generated::village_wide(root) : generated::village_portrait(root);
  out.dialogue = wide ? generated::dialogue_wide(root) : generated::dialogue_portrait(root);
  out.recruitment = wide ? generated::recruitment_wide(root) : generated::recruitment_portrait(root);
  out.objectives = wide ? generated::objectives_wide(root) : generated::objectives_portrait(root);
  out.commands = list_rows<village_actions.size()>(out.village.commands);
  out.choices = compose_story_list(out.dialogue.items, out.dialogue.pages, out.dialogue.back);
  out.recruits = compose_story_list(out.recruitment.items, out.recruitment.pages, out.recruitment.back);
  out.goals = compose_story_list(out.objectives.items, out.objectives.pages, out.objectives.back);
  return out;
}
constexpr bool story_screen(Screen screen) {
  return screen == Screen::Village || screen == Screen::Dialogue ||
      screen == Screen::Recruitment || screen == Screen::Objectives;
}
constexpr std::optional<Action> story_hit(const StoryLayout& layout, Screen screen,
    float x, float y, std::size_t visible, bool previous, bool next) {
  if (!story_screen(screen)) return std::nullopt;
  if (screen == Screen::Village) {
    if (layout.village.back.contains(x, y)) return Action{ActionKind::Back};
    for (std::size_t i = 0; i < layout.commands.size(); ++i)
      if (layout.commands[i].contains(x, y)) return Action{village_actions[i]};
    return std::nullopt;
  }
  const auto& list = screen == Screen::Dialogue ? layout.choices :
      screen == Screen::Recruitment ? layout.recruits : layout.goals;
  if (list.back.contains(x, y)) return Action{ActionKind::Back};
  if (previous && list.pages.previous.contains(x, y)) return Action{ActionKind::PreviousPage};
  if (next && list.pages.next.contains(x, y)) return Action{ActionKind::NextPage};
  if (screen != Screen::Objectives)
    for (std::size_t i = 0; i < list.rows.size() && i < visible; ++i)
      if (list.rows[i].contains(x, y))
        return Action{screen == Screen::Dialogue ? ActionKind::StoryChoice : ActionKind::ClaimRecruit, i};
  return std::nullopt;
}
}
