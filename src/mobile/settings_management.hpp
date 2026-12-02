#pragma once
#include <string>
#include "apk_update.hpp"
#include "settings_layout.hpp"
#include "widgets.hpp"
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
  bool draw(SDL_Renderer* renderer, Screen screen, int overdrive, const SettingsLayout& layout) const {
    if (screen != Screen::Settings) return false;
    const auto& r = layout.regions;
    clear_background(renderer);
    label(renderer, r.title.x, r.title.y, "SETTINGS");
    label(renderer, r.speed_summary.x, r.speed_summary.y, "OVERDRIVE");
    label(renderer, r.speed_summary.x, r.speed_summary.y + theme::heading_height,
          "Simulation speed: " + std::to_string(overdrive) + "x");
    for (std::size_t i = 0; i < layout.speeds.size(); ++i)
      button(renderer, layout.speeds[i], std::to_string(i + 1) + "x",
             static_cast<int>(i + 1) == overdrive);
    label(renderer, r.note.x, r.note.y, "Changes world speed, not combat rules.");
    button(renderer, r.update, "Update APK (staging)");
    label(renderer, r.feedback.x, r.feedback.y, update_feedback_);
    button(renderer, r.back, "Back to combat");
    return true;
  }
};
}
