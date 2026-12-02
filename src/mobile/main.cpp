#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <chrono>
#include <cstdint>
#include <exception>
#include <optional>
#include <memory>
#include <string>
#include <utility>

#include "fl/context.hpp"
#include "platform.hpp"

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
#include "outcome_wiring.hpp"

namespace {
using namespace fl::mobile;
int run(SDL_Renderer* renderer, const GpuProbeResult& gpu_probe,
        fl::presentation::SessionContext initial,
        fl::presentation::SessionSelectionIntents selection_intents,
        fl::presentation::SessionSelectionOutcomes selection_outcomes) {
  using namespace fl::presentation;
  std::optional<SessionContext> active{std::move(initial)};
  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  bool running = true;
  bool paused = false;
  bool layout_dirty = true;
  std::size_t selected = 0;
  Navigation navigation;
  BattlefieldScene battlefield;
  BestiaryView bestiary;
  bool chaos_game=false;
  std::size_t journey_selected=0;
  const auto active_game = [&]() -> SessionContext& { return *active; };
  const auto active_account = [&]() { return active->account; };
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
  OutcomeWiring outcomes;
  const auto bind_party = [&] {
    outcomes.bind_party(active->party_events(selected).outcomes, character, towers);
  };
  bind_party();
  outcomes.bind_story(active->story_outcomes, story, navigation);
  auto session_changed = selection_outcomes.subscribe<SessionChanged>([&](const auto& event) {
    if (event.chaos) journey_selected=selected;
    active.emplace(event.context);
    chaos_game=event.chaos;
    selected=event.chaos ? 0 : journey_selected;
    bind_party();
    outcomes.bind_story(active->story_outcomes, story, navigation);
    log.cancel(); log.live();
    character.inspected=entt::null;
    character.clear_lists(); story.clear_lists();
    previous=Clock::now();
  });
  const auto start_journey = [&] {
    selection_intents.publish(JourneyRequested{});
  };
  BackBus back_events;
  const BackIntents back{back_events};
  BackWiring back_wiring{back_events, navigation, log};
  auto exit_chaos = back_events.subscribe<BackAtRoot>([&](const auto&) {
    if (chaos_game) start_journey();
  });
  auto screen_changed = navigation.observe([&](const ScreenChanged& change) {
    active_game().events.publish(fl::events::SimulationViewPaused{
        change.current == Screen::Bestiary});
    log.cancel();
    if (change.current == Screen::Combat) {
      character.inspected = entt::null;
      log.live();
    }
    character.clear_lists();
    story.clear_lists();
    layout_dirty = true;
  });
  struct Activated { Action action; std::size_t first; };
  seerin::VariantBus<std::variant<Activated>> actions;
  auto character_input = actions.subscribe<Activated>([&](const Activated& input) {
    character.handle(input.action, active_account(), selected,
                     active->party_events(selected).intents, navigation, input.first);
  });
  auto tower_input = actions.subscribe<Activated>([&](const Activated& input) {
    if (!chaos_game)
      towers.handle(input.action, active_account(), selected,
                    active->party_events(selected).intents, navigation);
  });
  auto story_input = actions.subscribe<Activated>([&](const Activated& input) {
    if (chaos_game && input.action.kind == ActionKind::OpenVillage) {
      start_journey();
      return;
    }
    story.handle(input.action, active->story, active->story_intents, navigation, input.first);
  });
  auto log_input = actions.subscribe<Activated>([&](const Activated& input) {
    log.handle(input.action, active_account(), selected, navigation);
  });
  auto settings_input = actions.subscribe<Activated>([&](const Activated& input) {
    if (input.action.kind == ActionKind::SetOverdrive) {
      active->events.publish(fl::events::SimulationRateRequested{static_cast<int>(input.action.party)});
      previous = Clock::now();
    } else {
      settings.handle(input.action, navigation, [](const char* url) { return SDL_OpenURL(url); });
    }
  });
  const auto active_pagination = [&]() -> Pagination& {
    if (navigation.current() == Screen::Skills) return character.skill_pages;
    if (StoryManagement::paginated(navigation.current())) return story.story_pages;
    return character.item_pages;
  };
  auto shell_input = actions.subscribe<Activated>([&](const Activated& input) {
    switch (input.action.kind) {
    case ActionKind::SelectParty:
      selected = input.action.party;
      bind_party();
      break;
    case ActionKind::PreviousPage: active_pagination().previous(); break;
    case ActionKind::NextPage: active_pagination().next(); break;
    case ActionKind::Back: back.publish(BackRequested{}); break;
    case ActionKind::ToggleAutoplay:
      active->events.publish(fl::events::SimulationAutoplayToggleRequested{});
      previous = Clock::now();
      break;
    default: break;
    }
  });
  const auto activate = [&](float x, float y) {
    if (navigation.current() == Screen::Bestiary) {
      if (bestiary.activate(logical_canvas,x,y)) back.publish(BackRequested{});
      return;
    }
    if (navigation.current() == Screen::Combat) {
      if (zoo_button(combat_layout.title).contains(x,y)) {
        navigation.open<Screen::Bestiary>(); return;
      }
      if (chaos_button(combat_layout.title).contains(x,y)) {
        selection_intents.publish(ChaosRequested{});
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
      count = story.count(navigation.current(), game.story);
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
    if (action) actions.emit(Activated{*action, first});
  };
  while (running) {
    bool canvas_ready = configure();
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT: running = false; break;
      case SDL_EVENT_KEY_DOWN:
        if (!paused && !event.key.repeat &&
            (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_AC_BACK)) back.publish(BackRequested{});
        break;
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED:
        log.cancel(); canvas_ready = configure(); break;
      case SDL_EVENT_WILL_ENTER_BACKGROUND: log.cancel(); paused = true;
        active_game().events.publish(fl::events::SimulationSuspended{}); break;
      case SDL_EVENT_DID_ENTER_FOREGROUND: paused = false; previous = Clock::now();
        active_game().events.publish(fl::events::SimulationResumed{}); break;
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
      if (std::exchange(layout_dirty, false)) canvas_ready = configure();
    }
    if (!running) break;
    const auto now = Clock::now();
    if (!paused) {
      const auto frame_seconds=std::chrono::duration<double>(now - previous).count();
      auto& game=active_game();
      const auto account=active_account();
      if (navigation.current() == Screen::Bestiary) bestiary.advance(frame_seconds);
      game.events.publish(fl::events::WallTimeElapsed{frame_seconds});
      game.events.publish(fl::events::RenderPreparationRequested{});
      if (canvas_ready) {
        const auto& parties = account.account_data().parties();
        if ((navigation.current() == Screen::Character || navigation.current() == Screen::Equipment || navigation.current() == Screen::Skills) &&
            (selected >= parties.size() || !account.reg().valid(character.inspected) ||
             !parties[selected].members().contains(character.inspected))) {
          navigation.reset();
          character.inspected = entt::null;
        }
        if ((navigation.current() == Screen::Log || navigation.current() == Screen::Towers) && selected >= parties.size())
          navigation.reset();
        if (std::exchange(layout_dirty, false) && !configure())
          continue;
        if (navigation.current() == Screen::Bestiary) {
          bestiary.draw(renderer,logical_canvas,battlefield);
        } else if (navigation.current() == Screen::Skills) {
          character.refresh_skills(account);
          draw_skills(renderer, account, character.inspected, character.displayed_skills, character.skill_pages.page(), character.chosen_skill.value(), character.feedback, management_layout);
        } else if (story.draw(renderer, navigation.current(), game.story, story_layout)) {
        } else if (log.draw(renderer, account, selected, navigation.current())) {
        } else if (navigation.current() == Screen::Towers) {
          draw_towers(renderer, parties[selected], towers.tower, towers.floor, towers.feedback, tower_layout);
        } else if (settings.draw(renderer, navigation.current(), game.clock.beat_rate_multiplier(), settings_layout)) {
        } else if (navigation.current() == Screen::Equipment) {
          character.displayed_items = matching_equipment(account, parties[selected], character.slot);
          character.item_pages.refresh(character.displayed_items.size(), inventory_page_size);
          draw_equipment(renderer, account, character.inspected, character.slot, character.displayed_items, character.item_pages.page(), character.feedback, management_layout);
        } else if (navigation.current() == Screen::Character)
          draw_character(renderer, account, character.inspected, management_layout, character.feedback);
        else
          draw_combat(renderer, account, selected, game.clock.elapsed_beats(),
                      game.autoplay(),
                      game.clock.beat_rate_multiplier(), combat_layout);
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

namespace fl::mobile {
int run_platform(fl::presentation::SessionContext, fl::presentation::SessionSelectionBus&);
}

int fl::mobile::run_platform(fl::presentation::SessionContext initial,
                             fl::presentation::SessionSelectionIntents selection_intents,
        fl::presentation::SessionSelectionOutcomes selection_outcomes) {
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
  try { UiTypography typography(renderer); status = run(renderer, gpu_probe, std::move(initial), selection_intents, selection_outcomes); }
  catch (const std::exception& error) { SDL_Log("Fairlanes: %s", error.what()); }
  catch (...) { SDL_Log("Fairlanes: unknown exception"); }
  SDL_DestroyRenderer(renderer);
  if (device) SDL_DestroyGPUDevice(device);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return status;
}

int main(int, char**) { return fairlanes_mobile_entry(); }
