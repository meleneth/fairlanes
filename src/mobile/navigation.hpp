#pragma once
#include <boost/sml.hpp>
#include "layout.hpp"

namespace fl::mobile {
namespace navigation {
namespace sml = boost::sml;
template<Screen value> struct Route {};
template<Screen value> struct Open {};
struct Back {};
struct Reset {};
struct Table {
  auto operator()() const {
    using namespace sml;
    return make_transition_table(
      *state<Route<Screen::Combat>> + event<Open<Screen::Character>> = state<Route<Screen::Character>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Settings>> = state<Route<Screen::Settings>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Towers>> = state<Route<Screen::Towers>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Log>> = state<Route<Screen::Log>>,
      state<Route<Screen::Combat>> + event<Open<Screen::Village>> = state<Route<Screen::Village>>,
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
      state<Route<Screen::Objectives>> + event<Reset> = state<Route<Screen::Combat>>
    );
  }
};
}
enum class BackResult { CancelledGesture, Navigated, AtRoot };
class Navigation {
public:
  template<Screen destination> bool open() {
    return machine_.process_event(navigation::Open<destination>{});
  }
  bool back() { return machine_.process_event(navigation::Back{}); }
  template<class Cancel>
  BackResult request_back(bool gesture_active, Cancel cancel) {
    if (gesture_active) {
      cancel();
      return BackResult::CancelledGesture;
    }
    return back() ? BackResult::Navigated : BackResult::AtRoot;
  }
  void reset() { (void)machine_.process_event(navigation::Reset{}); }
  [[nodiscard]] Screen current() const {
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Character>>)) return Screen::Character;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Equipment>>)) return Screen::Equipment;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Skills>>)) return Screen::Skills;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Settings>>)) return Screen::Settings;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Towers>>)) return Screen::Towers;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Log>>)) return Screen::Log;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Village>>)) return Screen::Village;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Dialogue>>)) return Screen::Dialogue;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Recruitment>>)) return Screen::Recruitment;
    if (machine_.is(boost::sml::state<navigation::Route<Screen::Objectives>>)) return Screen::Objectives;
    return Screen::Combat;
  }
private:
  boost::sml::sm<navigation::Table> machine_;
};
} // namespace fl::mobile
