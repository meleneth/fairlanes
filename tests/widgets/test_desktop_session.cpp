#include <catch2/catch_test_macros.hpp>

#include "fl/desktop_session.hpp"
#include "fl/grand_central.hpp"

TEST_CASE("GrandCentral headless main loop honors cutoff", "[grand_central][headless][smoke]") {
  fl::GrandCentral gc{8, 5, 5};
  gc.innervate_event_system();

  fl::DesktopSession{gc.world_clock(), gc.frame_mutex(),
      [&gc](const std::function<bool()>& after) { return gc.advance_beat(after); },
      [] {}, [] { return ftxui::Component{}; }}.main_loop(fl::DesktopRunOptions{
      .no_ui = true,
      .overdrive = 8,
      .cutoff_seconds = 3.0,
  });
}
