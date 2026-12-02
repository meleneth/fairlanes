#pragma once
#include "progression_view.hpp"
#include "pagination.hpp"
#include "navigation.hpp"
#include "fl/primitives/objective_system.hpp"

namespace fl::mobile {
class StoryManagement {
  StoryState story;
  std::vector<std::string> displayed_recruits;
public:
  Pagination story_pages;
  void clear_lists() { displayed_recruits.clear(); }

  static bool paginated(Screen screen) {
    return screen == Screen::Dialogue || screen == Screen::Recruitment || screen == Screen::Objectives;
  }
  std::size_t count(Screen screen, const fl::primitives::ObjectiveSystem* system) const {
    if (screen == Screen::Dialogue) return dialogue_count(story);
    if (screen == Screen::Recruitment) return displayed_recruits.size();
    return system ? objective_count(*system) : 0;
  }
  bool handle(Action action, fl::primitives::ObjectiveSystem* system, Navigation& navigation, std::size_t first) {
    switch (action.kind) {
    case ActionKind::OpenVillage:
      if (system) navigation.open<Screen::Village>();
      return true;
    case ActionKind::OpenPub:
    case ActionKind::OpenVolunteer:
      if (auto* objectives = system) {
        auto& bus = objectives->bus();
        auto response = bus.subscribe<fl::events::DialogueResolved>([&](const auto& event) {
          if (!event.open) return;
          story = StoryState{event.dialogue, event.node, 0};
          story_pages.reset();
          navigation.open<Screen::Dialogue>();
        });
        bus.emit(fl::events::StoryEvent{fl::events::DialogueOpenRequested{
            action.kind == ActionKind::OpenPub ? "angry_fellow" : "second_volunteer"}});
      }
      return true;
    case ActionKind::BuyGear:
      if (auto* objectives = system)
        objectives->bus().emit(fl::events::StoryEvent{fl::events::VillagePurchaseRequested{"village_guard_hide"}});
      return true;
    case ActionKind::OpenRecruitment:
      story_pages.reset();
      story.page = 0;
      displayed_recruits.clear();
      navigation.open<Screen::Recruitment>();
      return true;
    case ActionKind::OpenObjectives:
      story.page = 0;
      navigation.open<Screen::Objectives>();
      return true;
    case ActionKind::StoryChoice:
      if (auto* objectives = system)
        {
          auto& bus = objectives->bus();
          auto response = bus.subscribe<fl::events::DialogueResolved>([&](const auto& event) {
            if (event.dialogue != story.dialogue) return;
            if (!event.open) navigation.back();
            else story = StoryState{event.dialogue, event.node, 0};
            story_pages.reset();
          });
          bus.emit(fl::events::StoryEvent{fl::events::DialogueChoiceRequested{
              story.dialogue, story.node, first + action.party}});
        }
      return true;
    case ActionKind::ClaimRecruit:
      if (auto* objectives = system)
        if (first + action.party < displayed_recruits.size())
          objectives->bus().emit(fl::events::StoryEvent{fl::events::RecruitmentClaimRequested{displayed_recruits[first + action.party]}});
      return true;
    default: return false;
    }
  }
  bool draw(SDL_Renderer* renderer, Screen screen, const fl::primitives::ObjectiveSystem* system, const StoryLayout& layout) {
    if (screen == Screen::Village && system) {
      draw_village(renderer, *system, layout);
    } else if (screen == Screen::Dialogue) {
      story_pages.refresh(dialogue_count(story), story_page_size);
      story.page = story_pages.page();
      draw_dialogue(renderer, story, layout);
    } else if (screen == Screen::Recruitment && system) {
      displayed_recruits = recruitment_ids(*system);
      story_pages.refresh(displayed_recruits.size(), story_page_size);
      story.page = story_pages.page();
      draw_recruitment(renderer, *system, displayed_recruits, story.page, layout);
    } else if (screen == Screen::Objectives && system) {
      story_pages.refresh(objective_count(*system), story_page_size);
      draw_objectives(renderer, *system, story_pages.page(), layout);
    } else return false;
    return true;
  }
};
}
