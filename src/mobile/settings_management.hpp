#pragma once
#include <string>
#include "apk_update.hpp"
#include "combat_view.hpp"
#include "navigation.hpp"

namespace fl::mobile {
class SettingsManagement {
  std::string update_feedback_;
public:
  template<class OpenUrl>
  bool handle(Action action, Navigation& navigation, OpenUrl open_url) {
    switch (action.kind) {
    case ActionKind::OpenSettings:
      update_feedback_.clear();
      navigation.open<Screen::Settings>();
      return true;
    case ActionKind::UpdateApk:
      if (navigation.current() == Screen::Settings)
        update_feedback_ = request_apk_update(open_url)
            ? "Download requested in browser." : "Could not open browser.";
      return true;
    default: return false;
    }
  }
  bool draw(SDL_Renderer* renderer, Screen screen, int overdrive) const {
    if (screen != Screen::Settings) return false;
    draw_settings(renderer, overdrive, update_feedback_);
    return true;
  }
};
}
