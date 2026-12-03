#pragma once
#include <boost/sml.hpp>
#include <type_traits>
#include <cstdint>
#include "layout.hpp"
#include "fl/events/event_capability.hpp"
#include "sr/variant_bus.hpp"

namespace fl::mobile {
namespace navigation {
namespace sml = boost::sml;
template<Screen value> struct Route {};
template<Screen value> struct Open {};
struct Back {};
struct Reset {};
struct CombatEquipment {};
template<class T> struct RouteTraits;
template<> struct RouteTraits<CombatEquipment> { static constexpr Screen screen = Screen::Equipment; };
template<Screen value> struct RouteTraits<Route<value>> {
  static constexpr Screen screen = value;
};
// Lifecycle records are produced by SML entry/exit actions, including direct
// controller-driven transitions. No observer or second navigation state.
struct Lifecycle {
  std::uint64_t revision{};
  Screen entered{Screen::Combat};
  std::optional<Screen> exited;
};
template<Screen screen>
struct Enter {
  void operator()(Lifecycle& lifecycle) const {
    lifecycle.entered = screen;
    ++lifecycle.revision;
  }
};
template<Screen screen>
struct Exit {
  void operator()(Lifecycle& lifecycle) const { lifecycle.exited = screen; }
};
struct Table {
  auto operator()() const {
    using namespace sml;
    return make_transition_table(
      *state<Route<Screen::Combat>> + event<Open<Screen::Character>> = state<Route<Screen::Character>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Settings>> = state<Route<Screen::Settings>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Towers>> = state<Route<Screen::Towers>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Log>> = state<Route<Screen::Log>>,
      state<Route<Screen::Combat>> + event<Open<Screen::ChaosAttract>> = state<Route<Screen::ChaosAttract>>,
      state<Route<Screen::ChaosAttract>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::ChaosAttract>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::ChaosAttract>> + sml::on_entry<sml::_> / Enter<Screen::ChaosAttract>{},
      state<Route<Screen::ChaosAttract>> + sml::on_exit<sml::_> / Exit<Screen::ChaosAttract>{},
      state<Route<Screen::Combat>> + event<Open<Screen::Bestiary>> = state<Route<Screen::Bestiary>>,
      state<Route<Screen::Bestiary>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Bestiary>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Bestiary>> + sml::on_entry<sml::_> / Enter<Screen::Bestiary>{},
      state<Route<Screen::Bestiary>> + sml::on_exit<sml::_> / Exit<Screen::Bestiary>{},
      state<Route<Screen::Combat>> + event<Open<Screen::Village>> = state<Route<Screen::Village>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Equipment>> = state<CombatEquipment>,
      state<CombatEquipment> + event<Back> = state<Route<Screen::Combat>>,
      state<CombatEquipment> + event<Reset> = state<Route<Screen::Combat>>,
      state<CombatEquipment> + sml::on_entry<sml::_> / Enter<Screen::Equipment>{},
      state<CombatEquipment> + sml::on_exit<sml::_> / Exit<Screen::Equipment>{},
      state<Route<Screen::Character>> + event<Open<Screen::Equipment>> = state<Route<Screen::Equipment>>,
      state<Route<Screen::Character>> + event<Open<Screen::Skills>> = state<Route<Screen::Skills>>,
      state<Route<Screen::Village>> + event<Open<Screen::Dialogue>> = state<Route<Screen::Dialogue>>,
      state<Route<Screen::Village>> + event<Open<Screen::Recruitment>> = state<Route<Screen::Recruitment>>,
      state<Route<Screen::Village>> + event<Open<Screen::Objectives>> = state<Route<Screen::Objectives>>,
      state<Route<Screen::Character>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Equipment>> + event<Back> = state<Route<Screen::Character>>,
      state<Route<Screen::Skills>> + event<Back> = state<Route<Screen::Character>>,
      state<Route<Screen::Settings>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Towers>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Log>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Village>> + event<Back> = state<Route<Screen::Combat>>,
      state<Route<Screen::Dialogue>> + event<Back> = state<Route<Screen::Village>>,
      state<Route<Screen::Recruitment>> + event<Back> = state<Route<Screen::Village>>,
      state<Route<Screen::Objectives>> + event<Back> = state<Route<Screen::Village>>,
      state<Route<Screen::Character>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Equipment>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Skills>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Settings>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Towers>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Log>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Village>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Dialogue>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Recruitment>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Objectives>> + event<Reset> = state<Route<Screen::Combat>>,
      state<Route<Screen::Combat>> + sml::on_entry<sml::_> / Enter<Screen::Combat>{},
      state<Route<Screen::Combat>> + sml::on_exit<sml::_> / Exit<Screen::Combat>{},
      state<Route<Screen::Character>> + sml::on_entry<sml::_> / Enter<Screen::Character>{},
      state<Route<Screen::Character>> + sml::on_exit<sml::_> / Exit<Screen::Character>{},
      state<Route<Screen::Equipment>> + sml::on_entry<sml::_> / Enter<Screen::Equipment>{},
      state<Route<Screen::Equipment>> + sml::on_exit<sml::_> / Exit<Screen::Equipment>{},
      state<Route<Screen::Settings>> + sml::on_entry<sml::_> / Enter<Screen::Settings>{},
      state<Route<Screen::Settings>> + sml::on_exit<sml::_> / Exit<Screen::Settings>{},
      state<Route<Screen::Towers>> + sml::on_entry<sml::_> / Enter<Screen::Towers>{},
      state<Route<Screen::Towers>> + sml::on_exit<sml::_> / Exit<Screen::Towers>{},
      state<Route<Screen::Log>> + sml::on_entry<sml::_> / Enter<Screen::Log>{},
      state<Route<Screen::Log>> + sml::on_exit<sml::_> / Exit<Screen::Log>{},
      state<Route<Screen::Skills>> + sml::on_entry<sml::_> / Enter<Screen::Skills>{},
      state<Route<Screen::Skills>> + sml::on_exit<sml::_> / Exit<Screen::Skills>{},
      state<Route<Screen::Village>> + sml::on_entry<sml::_> / Enter<Screen::Village>{},
      state<Route<Screen::Village>> + sml::on_exit<sml::_> / Exit<Screen::Village>{},
      state<Route<Screen::Dialogue>> + sml::on_entry<sml::_> / Enter<Screen::Dialogue>{},
      state<Route<Screen::Dialogue>> + sml::on_exit<sml::_> / Exit<Screen::Dialogue>{},
      state<Route<Screen::Recruitment>> + sml::on_entry<sml::_> / Enter<Screen::Recruitment>{},
      state<Route<Screen::Recruitment>> + sml::on_exit<sml::_> / Exit<Screen::Recruitment>{},
      state<Route<Screen::Objectives>> + sml::on_entry<sml::_> / Enter<Screen::Objectives>{},
      state<Route<Screen::Objectives>> + sml::on_exit<sml::_> / Exit<Screen::Objectives>{}
    );
  }
};
}
struct ScreenChanged {
  Screen current;
};
using ScreenBus = seerin::VariantBus<std::variant<ScreenChanged>>;

struct BackRequested {};
struct BackAtRoot {};
enum class BackResult { CancelledGesture, Navigated, AtRoot };
class Navigation {
public:
  Navigation() : machine_{lifecycle_} {}
  Navigation(const Navigation&) = delete;
  Navigation& operator=(const Navigation&) = delete;
  template<class Listener>
  auto observe(Listener&& listener) {
    return screens_.subscribe<ScreenChanged>(std::forward<Listener>(listener));
  }
  [[nodiscard]] const navigation::Lifecycle& lifecycle() const noexcept { return lifecycle_; }
  template<Screen destination> bool open() {
    return transition(navigation::Open<destination>{});
  }
  bool back() { return transition(navigation::Back{}); }
  template<class Cancel>
  BackResult request_back(bool gesture_active, Cancel cancel) {
    if (gesture_active) {
      cancel();
      return BackResult::CancelledGesture;
    }
    return back() ? BackResult::Navigated : BackResult::AtRoot;
  }
  void reset() { (void)transition(navigation::Reset{}); }
  // Dispatch presentation work from the authoritative SML state, not a second route table.
  template<class Visitor>
  void visit(Visitor&& visitor) const {
    machine_.visit_current_states([&](auto state) {
      using RouteType = typename decltype(state)::type;
      // SML also instantiates the visitor for its internal pseudo-state.
      if constexpr (requires { navigation::RouteTraits<RouteType>::screen; }) {
        visitor(std::integral_constant<Screen, navigation::RouteTraits<RouteType>::screen>{});
      }
    });
  }
  [[nodiscard]] Screen current() const {
    Screen result = Screen::Combat;
    visit([&](auto screen) { result = screen; });
    return result;
  }

private:
  template<class Event>
  bool transition(Event event) {
    const auto revision = lifecycle_.revision;
    const bool handled = machine_.process_event(event);
    if (revision != lifecycle_.revision) screens_.emit(ScreenChanged{lifecycle_.entered});
    return handled;
  }

  ScreenBus screens_;
  navigation::Lifecycle lifecycle_;
  boost::sml::sm<navigation::Table> machine_;
};
using BackBus = seerin::VariantBus<std::variant<BackRequested, BackAtRoot>>;
using BackIntents = fl::events::EventPublisher<BackBus, BackRequested>;

class BackWiring {
public:
  template<class Gesture>
  BackWiring(BackBus& bus, Navigation& navigation, Gesture& gesture)
      : request_(bus.subscribe<BackRequested>([&bus, &navigation, &gesture](const auto&) {
          if (navigation.request_back(gesture.active(), [&gesture] { gesture.cancel(); }) ==
              BackResult::AtRoot)
            bus.emit(BackAtRoot{});
        })) {}

private:
  BackBus::Subscription<BackRequested> request_;
};
} // namespace fl::mobile
