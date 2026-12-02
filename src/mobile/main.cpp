#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <chrono>
#include <cstdint>
#include <exception>
#include <optional>
#include <string>

#include "fl/context.hpp"
#include "fl/grand_central.hpp"

#include "layout.hpp"
#include "navigation.hpp"
#include "management_layout.hpp"
#include "pagination.hpp"
#include "selection.hpp"
#include "combat_view.hpp"
#include "character_view.hpp"
#include "equipment_view.hpp"
#include "tower_view.hpp"
#include "log_view.hpp"
#include "progression_view.hpp"
#include "fl/primitives/objective_system.hpp"
#include "fl/ecs/systems/manual_equipment.hpp"
#include "viewport.hpp"

namespace {
using namespace fl::mobile;
int run(SDL_Renderer* renderer) {
  fl::GrandCentral game{1, 1, 0, true, true, std::nullopt, true, true};
  game.innervate_event_system();
  const auto account = game.account_context(0);
  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  double pending = 0;
  bool running = true;
  bool paused = false;
  std::size_t selected = 0;
  Navigation navigation;
  Rect logical_canvas{0, 0, static_cast<float>(width), static_cast<float>(height)};
  auto combat_layout = compose_combat(logical_canvas);
  auto management_layout = compose_management(logical_canvas);
  const auto configure = [&] {
    const bool ready = configure_canvas(renderer, navigation.current() == Screen::Combat || navigation.current() == Screen::Character || navigation.current() == Screen::Equipment, &logical_canvas);
    if (ready && navigation.current() == Screen::Combat) combat_layout = compose_combat(logical_canvas);
    if (ready && (navigation.current() == Screen::Character || navigation.current() == Screen::Equipment)) management_layout = compose_management(logical_canvas);
    return ready;
  };
  entt::entity inspected = entt::null;
  auto slot = fl::loot::EquipmentSlot::mainhand;
  Pagination item_pages;
  Pagination skill_pages;
  Pagination story_pages;
  std::vector<entt::entity> displayed_items;
  std::string feedback;
  std::size_t tower = 0;
  int floor = 1;
  LogHistory history;
  std::vector<fl::skills::SkillKey> displayed_skills;
  Selection<fl::skills::SkillKey> chosen_skill;
  StoryState story;
  std::vector<std::string> displayed_recruits;
  float drag_remainder = 0;
  bool dragging_log = false;
  const auto scroll_log = [&](int delta) {
    const auto& parties = account.account_data().parties();
    if (navigation.current() == Screen::Log && selected < parties.size())
      history.scroll(parties[selected].log().entries(), delta);
  };
  const auto activate = [&](float x, float y) {
    const auto& parties = account.account_data().parties();
    const auto members = selected < parties.size() ? parties[selected].members().size() : 0;
    auto* pagination = &item_pages;
    std::size_t count = displayed_items.size();
    std::size_t size = inventory_page_size;
    if (navigation.current() == Screen::Skills) {
      pagination = &skill_pages; count = displayed_skills.size(); size = skill_page_size;
    }
    if (navigation.current() == Screen::Dialogue || navigation.current() == Screen::Recruitment ||
        navigation.current() == Screen::Objectives) {
      pagination = &story_pages; size = story_page_size;
      if (navigation.current() == Screen::Dialogue) count = dialogue_count(story);
      else if (navigation.current() == Screen::Recruitment) count = displayed_recruits.size();
      else count = game.objectives() ? objective_count(*game.objectives()) : 0;
    }
    pagination->refresh(count, size);
    const auto first = pagination->first();
    const auto action = navigation.current() == Screen::Combat ?
        combat_hit(combat_layout, x, y, parties.size(), members) :
        (navigation.current() == Screen::Character || navigation.current() == Screen::Equipment) ? management_hit(management_layout, navigation.current(), x, y,
                 pagination->visible(), pagination->has_previous(), pagination->has_next()) :
        hit_test(x, y, parties.size(), members, navigation.current(),
                 pagination->visible(), pagination->has_previous(), pagination->has_next());
    if (!action) return;
    switch (action->kind) {
    case ActionKind::OpenSkills:
      skill_pages.reset();
      chosen_skill.clear();
      displayed_skills.clear();
      feedback.clear();
      navigation.open<Screen::Skills>();
      break;
    case ActionKind::ChooseSkill:
      if (first + action->party < displayed_skills.size()) {
        chosen_skill.choose(displayed_skills[first + action->party]);
        feedback.clear();
      }
      break;
    case ActionKind::EquipSkill:
    case ActionKind::UnequipSkill:
      if (chosen_skill.value() && selected < parties.size() && parties[selected].members().contains(inspected))
        feedback = change_skill(account, inspected, *chosen_skill.value(), action->kind == ActionKind::EquipSkill)
            ? "Skills updated." : "Skill change rejected.";
      break;
    case ActionKind::OpenVillage:
      if (game.objectives()) navigation.open<Screen::Village>();
      break;
    case ActionKind::OpenPub:
    case ActionKind::OpenVolunteer:
      if (auto* objectives = game.objectives())
        if (open_dialogue(story, *objectives, action->kind == ActionKind::OpenPub ? "angry_fellow" : "second_volunteer")) {
          story_pages.reset();
          navigation.open<Screen::Dialogue>();
        }
      break;
    case ActionKind::BuyGear:
      if (auto* objectives = game.objectives())
        if (objectives->can_buy_village_guard_hide()) objectives->request_purchase("village_guard_hide");
      break;
    case ActionKind::OpenRecruitment:
      story_pages.reset();
      story.page = 0;
      displayed_recruits.clear();
      navigation.open<Screen::Recruitment>();
      break;
    case ActionKind::OpenObjectives:
      story.page = 0;
      navigation.open<Screen::Objectives>();
      break;
    case ActionKind::StoryChoice:
      if (auto* objectives = game.objectives())
        {
          if (!choose_dialogue(story, *objectives, first + action->party)) navigation.back();
          story_pages.reset();
        }
      break;
    case ActionKind::ClaimRecruit:
      if (auto* objectives = game.objectives())
        if (first + action->party < displayed_recruits.size())
          claim_recruitment(*objectives, displayed_recruits[first + action->party]);
      break;
    case ActionKind::OpenLog:
      history.live();
      navigation.open<Screen::Log>();
      break;
    case ActionKind::LogOlder: scroll_log(static_cast<int>(log_visible_rows)); break;
    case ActionKind::LogNewer: scroll_log(-static_cast<int>(log_visible_rows)); break;
    case ActionKind::LogLive: history.live(); break;
    case ActionKind::OpenTowers:
      if (selected < parties.size()) {
        tower = 0;
        floor = 1;
        const auto route = parties[selected].tower_route();
        if (route) {
          const auto& ids = fl::primitives::PartyData::kOriginBiomeIds;
          const auto it = std::find(ids.begin(), ids.end(), route->biome_id);
          if (it != ids.end()) tower = static_cast<std::size_t>(it - ids.begin());
          floor = route->floor;
        }
        feedback.clear();
        navigation.open<Screen::Towers>();
      }
      break;
    case ActionKind::ChooseTower:
      if (selected < parties.size()) {
        const auto biome = fl::primitives::PartyData::kOriginBiomeIds[action->party];
        if (parties[selected].biome_unlocked(biome)) {
          tower = action->party;
          floor = parties[selected].latest_tower_floor(biome);
          feedback.clear();
        }
      }
      break;
    case ActionKind::FloorMinus: floor = std::max(1, floor - 1); break;
    case ActionKind::FloorFirst: floor = 1; break;
    case ActionKind::FloorPlus:
    case ActionKind::FloorLatest:
      if (selected < parties.size()) {
        const int latest = parties[selected].latest_tower_floor(
            fl::primitives::PartyData::kOriginBiomeIds[tower]);
        floor = std::max(1, action->kind == ActionKind::FloorLatest ? latest :
            std::min(latest, floor + 1));
      }
      break;
    case ActionKind::ConfirmTower:
      if (selected < parties.size()) {
        auto& party = account.account_data().party(selected);
        const bool queued = party.has_encounter();
        if (party.select_tower(fl::primitives::PartyData::kOriginBiomeIds[tower], floor))
          feedback = queued ? "Queued for next encounter." : "Destination selected.";
        else feedback = "Destination rejected.";
      }
      break;
    case ActionKind::OpenSettings: navigation.open<Screen::Settings>(); break;
    case ActionKind::SetOverdrive:
      game.world_clock().set_beat_rate_multiplier(static_cast<int>(action->party));
      // Do not reinterpret time accumulated at the previous speed.
      pending = 0;
      previous = Clock::now();
      break;
    case ActionKind::SelectParty: selected = action->party; break;
    case ActionKind::InspectCharacter:
      inspected = parties[selected].members()[action->party].member_id();
      navigation.open<Screen::Character>();
      break;
    case ActionKind::SelectSlot:
      slot = fl::loot::kEquipmentSlots[action->party];
      item_pages.reset();
      feedback.clear();
      displayed_items.clear();
      navigation.open<Screen::Equipment>();
      break;
    case ActionKind::PreviousPage:
    case ActionKind::NextPage:
      if (action->kind == ActionKind::PreviousPage) pagination->previous();
      else pagination->next();
      break;
    case ActionKind::EquipItem:
      if (selected < parties.size() && first + action->party < displayed_items.size()) {
        auto& party = account.account_data().party(selected);
        const auto item = displayed_items[first + action->party];
        const bool equipped = fl::ecs::systems::ManualEquipmentSystem::commit(
            party.party_ctx(), fl::events::EquipmentEquipRequested{inspected, slot, item});
        feedback = equipped ? "Equipment updated." : "Equip rejected.";
        displayed_items.clear();
      }
      break;
    case ActionKind::Back:
      navigation.back();
      if (navigation.current() == Screen::Combat) {
        inspected = entt::null;
        history.live();
        dragging_log = false;
      }
      displayed_items.clear();
      displayed_skills.clear();
      displayed_recruits.clear();
      break;
    case ActionKind::ToggleAutoplay:
      if (auto* objectives = game.objectives())
        objectives->request_autoplay(!objectives->autoplay_enabled());
      break;
    }
  };
  while (running) {
    bool canvas_ready = configure();
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
      const auto previous_screen = navigation.current();
      switch (event.type) {
      case SDL_EVENT_QUIT: running = false; break;
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
        canvas_ready = configure(); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: paused = true; pending = 0; break;
      case SDL_EVENT_DID_ENTER_FOREGROUND: paused = false; previous = Clock::now(); break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (canvas_ready && !paused && event.button.button == SDL_BUTTON_LEFT &&
            event.button.which != SDL_TOUCH_MOUSEID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event))
          activate(event.button.x, event.button.y);
        break;
      case SDL_EVENT_FINGER_DOWN:
        if (canvas_ready && !paused && event.tfinger.touchID != SDL_MOUSE_TOUCHID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event)) {
          dragging_log = navigation.current() == Screen::Log && log_body.contains(event.tfinger.x, event.tfinger.y);
          drag_remainder = 0;
          if (!dragging_log) activate(event.tfinger.x, event.tfinger.y);
        }
        break;
      case SDL_EVENT_FINGER_MOTION:
        if (canvas_ready && !paused && dragging_log && event.tfinger.touchID != SDL_MOUSE_TOUCHID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event)) {
          drag_remainder += event.tfinger.dy;
          const int rows = static_cast<int>(drag_remainder / 14.0F);
          drag_remainder -= static_cast<float>(rows) * 14.0F;
          scroll_log(rows);
        }
        break;
      case SDL_EVENT_FINGER_UP: dragging_log = false; break;
      case SDL_EVENT_MOUSE_WHEEL:
        if (!paused && navigation.current() == Screen::Log)
          scroll_log(static_cast<int>(event.wheel.y * 3.0F));
        break;
      default: break;
      }
      if (previous_screen != navigation.current()) canvas_ready = configure();
    }
    if (!running) break;
    const auto now = Clock::now();
    if (!paused) {
      pending += std::chrono::duration<double>(now - previous).count();
      const double interval = 1.0 / game.world_clock().effective_beats_per_wall_second();
      // Bound work per frame, retaining unprocessed simulation time.
      for (int i = 0; i < 32 && pending >= interval; ++i) {
        game.advance_beat();
        pending -= interval;
      }
      game.resolve_visuals_for_render();
      for (const auto& party : account.account_data().parties())
        if (party.log().max_entries() != log_capacity) party.log().set_max_entries(log_capacity);
      if (canvas_ready) {
        const auto before_validation = navigation.current();
        const auto& parties = account.account_data().parties();
        if ((navigation.current() == Screen::Character || navigation.current() == Screen::Equipment || navigation.current() == Screen::Skills) &&
            (selected >= parties.size() || !account.reg().valid(inspected) ||
             !parties[selected].members().contains(inspected))) {
          navigation.reset();
          inspected = entt::null;
        }
        if ((navigation.current() == Screen::Log || navigation.current() == Screen::Towers) && selected >= parties.size())
          navigation.reset();
        if (before_validation != navigation.current() && !configure()) continue;
        if (navigation.current() == Screen::Skills) {
          displayed_skills = known_skills(account, inspected);
          skill_pages.refresh(displayed_skills.size(), skill_page_size);
          chosen_skill.validate([&](const auto& skill) {
            return std::find(displayed_skills.begin(), displayed_skills.end(), skill) != displayed_skills.end();
          });
          draw_skills(renderer, account, inspected, displayed_skills, skill_pages.page(), chosen_skill.value(), feedback);
        } else if (navigation.current() == Screen::Village && game.objectives()) {
          draw_village(renderer, *game.objectives());
        } else if (navigation.current() == Screen::Dialogue) {
          story_pages.refresh(dialogue_count(story), story_page_size);
          story.page = story_pages.page();
          draw_dialogue(renderer, story);
        } else if (navigation.current() == Screen::Recruitment && game.objectives()) {
          displayed_recruits = recruitment_ids(*game.objectives());
          story_pages.refresh(displayed_recruits.size(), story_page_size);
          story.page = story_pages.page();
          draw_recruitment(renderer, *game.objectives(), displayed_recruits, story.page);
        } else if (navigation.current() == Screen::Objectives && game.objectives()) {
          story_pages.refresh(objective_count(*game.objectives()), story_page_size);
          draw_objectives(renderer, *game.objectives(), story_pages.page());
        } else if (navigation.current() == Screen::Log) {
          draw_log(renderer, parties[selected].log(), history);
        } else if (navigation.current() == Screen::Towers) {
          draw_towers(renderer, parties[selected], tower, floor, feedback);
        } else if (navigation.current() == Screen::Settings) {
          draw_settings(renderer, game.world_clock().beat_rate_multiplier());
        } else if (navigation.current() == Screen::Equipment) {
          displayed_items = matching_equipment(account, parties[selected], slot);
          item_pages.refresh(displayed_items.size(), inventory_page_size);
          draw_equipment(renderer, account, inspected, slot, displayed_items, item_pages.page(), feedback, management_layout);
        } else if (navigation.current() == Screen::Character)
          draw_character(renderer, account, inspected, management_layout);
        else
          draw_combat(renderer, account, selected, game.world_clock().elapsed_beats(),
                      game.objectives() && game.objectives()->autoplay_enabled(),
                      game.world_clock().beat_rate_multiplier(), combat_layout);
        SDL_RenderPresent(renderer);
      }
    }
    previous = now;
    SDL_Delay(paused ? 50 : 8);
  }
  return 0;
}
} // namespace

int main(int, char**) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL_Init: %s", SDL_GetError());
    return 1;
  }
  SDL_Window* window = nullptr;
  SDL_Renderer* renderer = nullptr;
  if (!SDL_CreateWindowAndRenderer("Fairlanes", width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                   &window, &renderer)) {
    SDL_Log("Create window: %s", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  int status = 1;
  try { status = run(renderer); }
  catch (const std::exception& error) { SDL_Log("Fairlanes: %s", error.what()); }
  catch (...) { SDL_Log("Fairlanes: unknown exception"); }
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return status;
}
