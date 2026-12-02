#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <chrono>
#include <cstdint>
#include <exception>
#include <optional>
#include <memory>
#include <string>

#include "fl/context.hpp"
#include "fl/grand_central.hpp"

#include "layout.hpp"
#include "theme.hpp"
#include "settings_management.hpp"
#include "pointer_capture.hpp"
#include "navigation.hpp"
#include "management_layout.hpp"
#include "pagination.hpp"
#include "character_management.hpp"
#include "combat_view.hpp"
#include "character_view.hpp"
#include "equipment_view.hpp"
#include "tower_view.hpp"
#include "tower_management.hpp"
#include "log_management.hpp"
#include "story_management.hpp"
#include "fl/primitives/objective_system.hpp"
#include "viewport.hpp"
#include "viewport_debug.hpp"
#include "gpu_probe.hpp"
#include "battlefield_scene.hpp"
#include "bestiary_view.hpp"
#include "component_registry.hpp"

namespace {
using namespace fl::mobile;
int run(SDL_Renderer* renderer, const GpuProbeResult& gpu_probe) {
  fl::GrandCentral journey_game{1, 1, 0, true, true, std::nullopt, true, true};
  journey_game.innervate_event_system();
  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  bool running = true;
  bool paused = false;
  std::size_t selected = 0;
  Navigation navigation;
  BattlefieldScene battlefield;
  BestiaryView bestiary;
  constexpr std::uint64_t chaos_seed=0xFA17ULL;
  constexpr std::uint8_t chaos_parties=5;
  std::unique_ptr<fl::GrandCentral> chaos_game;
  bool chaos_autoplay=true;
  std::size_t journey_selected=0;
  const auto active_game = [&]() -> fl::GrandCentral& { return chaos_game ? *chaos_game : journey_game; };
  const auto active_account = [&]() { return active_game().account_context(0); };
  const auto zoo_button=[](Rect title) { return Rect{title.x,title.y,title.w/2-2,title.h}; };
  const auto chaos_button=[](Rect title) { return Rect{title.x+title.w/2+2,title.y,title.w/2-2,title.h}; };
  Rect logical_canvas{0, 0, static_cast<float>(width), static_cast<float>(height)};
  auto combat_layout = compose_combat(logical_canvas);
  auto management_layout = compose_management(logical_canvas);
  auto settings_layout = compose_settings(logical_canvas);
  auto tower_layout = compose_towers(logical_canvas);
  auto story_layout = compose_story(logical_canvas);
  ComponentRegistry<StoryManagement, CharacterManagement, SettingsManagement,
                    ViewportDebug, TowerManagement, LogManagement> components;
  auto& story = components.emplace<StoryManagement>("story");
  auto& character = components.emplace<CharacterManagement>("character");
  auto& settings = components.emplace<SettingsManagement>("settings");
  auto& viewport_debug = components.emplace<ViewportDebug>("viewport_debug");
  viewport_debug.set_gpu_probe(gpu_probe);
  auto& towers = components.emplace<TowerManagement>("towers");
  auto& log = components.emplace<LogManagement>("log");
  const auto configure = [&] {
    const bool ready = configure_canvas(renderer, &logical_canvas);
    if (ready && navigation.current() == Screen::Combat) combat_layout = compose_combat(logical_canvas);
    if (ready && management_screen(navigation.current())) management_layout = compose_management(logical_canvas);
    if (ready && navigation.current() == Screen::Settings) settings_layout = compose_settings(logical_canvas);
    if (ready && navigation.current() == Screen::Towers) tower_layout = compose_towers(logical_canvas);
    if (ready && story_screen(navigation.current())) story_layout = compose_story(logical_canvas);
    if (ready && navigation.current() == Screen::Log) log.configure(logical_canvas);
    return ready;
  };
  const auto touch_pointer = [](const SDL_TouchFingerEvent& e) {
    return PointerId{PointerDevice::Touch, static_cast<std::int64_t>(e.touchID), static_cast<std::int64_t>(e.fingerID)};
  };
  const auto mouse_pointer = [](SDL_MouseID id) {
    return PointerId{PointerDevice::Mouse, static_cast<std::int64_t>(id), 0};
  };
  const auto start_journey = [&] {
    log.cancel(); log.live();
    character.inspected=entt::null;
    character.clear_lists(); story.clear_lists();
    chaos_game.reset(); selected=journey_selected;
    active_game().session_bus().emit(fl::events::SessionEvent{fl::events::SimulationClockReset{}});
    previous=Clock::now();
  };
  const auto request_back = [&] {
    const auto result = navigation.request_back(log.active(), [&] { log.cancel(); });
    if (result == BackResult::AtRoot && chaos_game) { start_journey(); return; }
    if (result != BackResult::Navigated) return;
    if (navigation.current() == Screen::Combat) {
      character.inspected = entt::null;
      log.live();
    }
    character.clear_lists();
    story.clear_lists();
  };
  const auto activate = [&](float x, float y) {
    if (navigation.current() == Screen::Bestiary) {
      if (bestiary.activate(logical_canvas,x,y)) request_back();
      return;
    }
    if (navigation.current() == Screen::Combat) {
      if (zoo_button(combat_layout.title).contains(x,y)) {
        navigation.open<Screen::Bestiary>(); return;
      }
      if (chaos_button(combat_layout.title).contains(x,y)) {
        if (!chaos_game) {
          journey_selected=selected;
          chaos_game=std::make_unique<fl::GrandCentral>(1,chaos_parties,5,false,false,chaos_seed,false,false);
          chaos_game->innervate_event_system(false);
          chaos_autoplay=true; selected=0;
          previous=Clock::now();
          log.live(); character.inspected=entt::null; character.clear_lists();
        }
        return;
      }
    }
    if (viewport_debug.activate(navigation.current(), x, y, settings_layout)) return;
    auto& game=active_game();
    const auto account=active_account();
    const auto& parties = account.account_data().parties();
    const auto members = selected < parties.size() ? parties[selected].members().size() : 0;
    auto* pagination = &character.item_pages;
    std::size_t count = character.displayed_items.size();
    std::size_t size = inventory_page_size;
    if (navigation.current() == Screen::Skills) {
      pagination = &character.skill_pages; count = character.displayed_skills.size(); size = skill_page_size;
    }
    if (StoryManagement::paginated(navigation.current())) {
      pagination = &story.story_pages; size = story_page_size;
      count = story.count(navigation.current(), game.objectives());
    }
    pagination->refresh(count, size);
    const auto first = pagination->first();
    const auto action = navigation.current() == Screen::Combat ?
        combat_hit(combat_layout, x, y, parties.size(), members) :
        management_screen(navigation.current()) ? management_hit(management_layout, navigation.current(), x, y,
                 pagination->visible(), pagination->has_previous(), pagination->has_next()) :
        navigation.current() == Screen::Settings ? settings_hit(settings_layout, x, y) :
        navigation.current() == Screen::Towers ? towers_hit(tower_layout, x, y) :
        story_screen(navigation.current()) ? story_hit(story_layout, navigation.current(), x, y,
                 pagination->visible(), pagination->has_previous(), pagination->has_next()) :
        log.hit(x, y);
    if (!action) return;
    if (chaos_game && action->kind == ActionKind::OpenVillage) { start_journey(); return; }
    if (chaos_game && action->kind == ActionKind::OpenTowers) return;
    if (character.handle(*action, account, selected, navigation, first)) return;
    if (towers.handle(*action, account, selected, navigation)) return;
    if (story.handle(*action, game.objectives(), navigation, first)) return;
    if (log.handle(*action, account, selected, navigation)) return;
    if (settings.handle(*action, navigation, [](const char* url) { return SDL_OpenURL(url); })) return;
    switch (action->kind) {
    case ActionKind::OpenSkills:
    case ActionKind::ChooseSkill:
    case ActionKind::EquipSkill:
    case ActionKind::UnequipSkill:
    case ActionKind::SetAffinity:
    case ActionKind::InspectCharacter:
    case ActionKind::SelectSlot:
    case ActionKind::EquipItem: break;
    case ActionKind::OpenVillage:
    case ActionKind::OpenPub:
    case ActionKind::OpenVolunteer:
    case ActionKind::BuyGear:
    case ActionKind::OpenRecruitment:
    case ActionKind::OpenObjectives:
    case ActionKind::StoryChoice:
    case ActionKind::ClaimRecruit: break;
    case ActionKind::OpenLog:
    case ActionKind::LogOlder:
    case ActionKind::LogNewer:
    case ActionKind::LogLive: break;
    case ActionKind::OpenTowers:
    case ActionKind::ChooseTower:
    case ActionKind::FloorMinus:
    case ActionKind::FloorFirst:
    case ActionKind::FloorPlus:
    case ActionKind::FloorLatest:
    case ActionKind::ConfirmTower: break;
    case ActionKind::OpenSettings:
    case ActionKind::UpdateApk: break;
    case ActionKind::SetOverdrive:
      game.session_bus().emit(fl::events::SessionEvent{
          fl::events::SimulationRateRequested{static_cast<int>(action->party)}});
      previous = Clock::now();
      break;
    case ActionKind::SelectParty: selected = action->party; break;
    case ActionKind::PreviousPage:
    case ActionKind::NextPage:
      if (action->kind == ActionKind::PreviousPage) pagination->previous();
      else pagination->next();
      break;
    case ActionKind::Back: request_back(); break;
    case ActionKind::ToggleAutoplay:
      if (chaos_game) {
        chaos_autoplay=!chaos_autoplay;
        game.session_bus().emit(fl::events::SessionEvent{fl::events::SimulationClockReset{}});
        previous=Clock::now();
      }
      else if (auto* objectives = game.objectives())
        objectives->bus().emit(fl::events::StoryEvent{fl::events::AutoplayRequested{!objectives->autoplay_enabled()}});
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
      case SDL_EVENT_KEY_DOWN:
        if (!paused && !event.key.repeat &&
            (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_AC_BACK)) request_back();
        break;
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
        log.cancel(); canvas_ready = configure(); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: log.cancel(); paused = true;
        active_game().session_bus().emit(fl::events::SessionEvent{fl::events::SimulationSuspended{}}); break;
      case SDL_EVENT_DID_ENTER_FOREGROUND: paused = false; previous = Clock::now();
        active_game().session_bus().emit(fl::events::SessionEvent{fl::events::SimulationResumed{}}); break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (canvas_ready && !paused && event.button.button == SDL_BUTTON_LEFT &&
            event.button.which != SDL_TOUCH_MOUSEID && !log.active() &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event)) {
          if (!log.begin(navigation.current(), mouse_pointer(event.button.which), event.button.x, event.button.y))
            activate(event.button.x, event.button.y);
        }
        break;
      case SDL_EVENT_MOUSE_MOTION:
        if (canvas_ready && !paused && event.motion.which != SDL_TOUCH_MOUSEID &&
            log.active() && SDL_ConvertEventToRenderCoordinates(renderer, &event))
          log.move(active_account(), selected, navigation.current(), mouse_pointer(event.motion.which), event.motion.yrel);
        break;
      case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event.button.button == SDL_BUTTON_LEFT && event.button.which != SDL_TOUCH_MOUSEID)
          log.end(mouse_pointer(event.button.which));
        break;
      case SDL_EVENT_FINGER_DOWN:
        if (canvas_ready && !paused && event.tfinger.touchID != SDL_MOUSE_TOUCHID &&
            !log.active() && SDL_ConvertEventToRenderCoordinates(renderer, &event)) {
          if (!log.begin(navigation.current(), touch_pointer(event.tfinger), event.tfinger.x, event.tfinger.y))
            activate(event.tfinger.x, event.tfinger.y);
        }
        break;
      case SDL_EVENT_FINGER_MOTION:
        if (canvas_ready && !paused && log.active() && event.tfinger.touchID != SDL_MOUSE_TOUCHID &&
            SDL_ConvertEventToRenderCoordinates(renderer, &event))
          log.move(active_account(), selected, navigation.current(), touch_pointer(event.tfinger), event.tfinger.dy);
        break;
      case SDL_EVENT_FINGER_UP:
        if (event.tfinger.touchID != SDL_MOUSE_TOUCHID) log.end(touch_pointer(event.tfinger));
        break;
      case SDL_EVENT_FINGER_CANCELED:
        if (event.tfinger.touchID != SDL_MOUSE_TOUCHID) log.end(touch_pointer(event.tfinger));
        break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: log.cancel(); break;
      case SDL_EVENT_MOUSE_WHEEL:
        if (!paused)
          log.scroll(active_account(), selected, navigation.current(), static_cast<int>(event.wheel.y * 3.0F));
        break;
      default: break;
      }
      if (previous_screen != navigation.current()) {
        log.cancel();
        canvas_ready = configure();
      }
    }
    if (!running) break;
    const auto now = Clock::now();
    if (!paused) {
      const auto frame_seconds=std::chrono::duration<double>(now - previous).count();
      auto& game=active_game();
      const auto account=active_account();
      const bool advance_world=navigation.current()!=Screen::Bestiary && (!chaos_game || chaos_autoplay);
      if (navigation.current() == Screen::Bestiary) bestiary.advance(frame_seconds);
      if (advance_world)
        game.session_bus().emit(fl::events::SessionEvent{fl::events::WallTimeElapsed{frame_seconds}});
      game.session_bus().emit(fl::events::SessionEvent{fl::events::RenderPreparationRequested{}});
      for (const auto& party : account.account_data().parties())
        if (party.log().max_entries() != log_capacity) party.log().set_max_entries(log_capacity);
      if (canvas_ready) {
        const auto before_validation = navigation.current();
        const auto& parties = account.account_data().parties();
        if ((navigation.current() == Screen::Character || navigation.current() == Screen::Equipment || navigation.current() == Screen::Skills) &&
            (selected >= parties.size() || !account.reg().valid(character.inspected) ||
             !parties[selected].members().contains(character.inspected))) {
          navigation.reset();
          character.inspected = entt::null;
        }
        if ((navigation.current() == Screen::Log || navigation.current() == Screen::Towers) && selected >= parties.size())
          navigation.reset();
        if (before_validation != navigation.current()) {
          log.cancel();
          if (!configure()) continue;
        }
        if (navigation.current() == Screen::Bestiary) {
          bestiary.draw(renderer,logical_canvas,battlefield);
        } else if (navigation.current() == Screen::Skills) {
          character.refresh_skills(account);
          draw_skills(renderer, account, character.inspected, character.displayed_skills, character.skill_pages.page(), character.chosen_skill.value(), character.feedback, management_layout);
        } else if (story.draw(renderer, navigation.current(), game.objectives(), story_layout)) {
        } else if (log.draw(renderer, account, selected, navigation.current())) {
        } else if (navigation.current() == Screen::Towers) {
          draw_towers(renderer, parties[selected], towers.tower, towers.floor, towers.feedback, tower_layout);
        } else if (settings.draw(renderer, navigation.current(), game.world_clock().beat_rate_multiplier(), settings_layout)) {
        } else if (navigation.current() == Screen::Equipment) {
          character.displayed_items = matching_equipment(account, parties[selected], character.slot);
          character.item_pages.refresh(character.displayed_items.size(), inventory_page_size);
          draw_equipment(renderer, account, character.inspected, character.slot, character.displayed_items, character.item_pages.page(), character.feedback, management_layout);
        } else if (navigation.current() == Screen::Character)
          draw_character(renderer, account, character.inspected, management_layout, character.feedback);
        else
          draw_combat(renderer, account, selected, game.world_clock().elapsed_beats(),
                      chaos_game ? chaos_autoplay : game.objectives() && game.objectives()->autoplay_enabled(),
                      game.world_clock().beat_rate_multiplier(), combat_layout);
        if (navigation.current() == Screen::Combat && chaos_game) {
          button(renderer,combat_layout.village,"Start",true);
          button(renderer,combat_layout.towers,"Towers",false,false);
        }
        if (navigation.current() == Screen::Combat) {
          button(renderer,zoo_button(combat_layout.title),"Zoo");
          button(renderer,chaos_button(combat_layout.title),"Chaos",static_cast<bool>(chaos_game));
          const auto region = combat_layout.battlefield;
          if (!battlefield.draw(renderer, region, battlefield_roster(account, selected)) && !battlefield.error().empty())
            label(renderer, region.x + 4, region.y + 4, "3D unavailable");
        }
        viewport_debug.draw(renderer, navigation.current(), logical_canvas, settings_layout);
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
  auto* window = SDL_CreateWindow("Fairlanes", width, height,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  if (!window) {
    SDL_Log("Create window: %s", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  const auto gpu_probe = fl::mobile::probe_gpu(window);
  SDL_Log("Fairlanes %s: %s", gpu_probe.status.c_str(), gpu_probe.detail.c_str());
  auto* device = fl::mobile::create_mobile_gpu_device();
  auto* renderer = device ? SDL_CreateGPURenderer(device, window) : nullptr;
  if (!renderer) {
    SDL_Log("GPU renderer unavailable: %s", SDL_GetError());
    if (device) SDL_DestroyGPUDevice(device);
    device = nullptr;
    renderer = SDL_CreateRenderer(window, nullptr);
  }
  if (!renderer) {
    SDL_Log("Create renderer after GPU probe: %s", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  int status = 1;
  try { UiTypography typography(renderer); status = run(renderer, gpu_probe); }
  catch (const std::exception& error) { SDL_Log("Fairlanes: %s", error.what()); }
  catch (...) { SDL_Log("Fairlanes: unknown exception"); }
  SDL_DestroyRenderer(renderer);
  if (device) SDL_DestroyGPUDevice(device);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return status;
}
