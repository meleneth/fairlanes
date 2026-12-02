#include <catch2/catch_test_macros.hpp>
#include "mobile/story_layout.hpp"

using namespace fl::mobile;

TEST_CASE("Responsive story geometry preserves commands and pagination") {
  for (const Rect canvas : {Rect{0, 0, 360, 640}, Rect{0, 0, 360, 800}, Rect{0, 0, 960, 540}}) {
    const auto layout = compose_story(canvas);
    const auto hit = [&](Screen screen, Rect r, std::size_t visible = story_page_size,
                         bool previous = true, bool next = true) {
      return story_hit(layout, screen, r.x + r.w / 2, r.y + r.h / 2, visible, previous, next);
    };
    for (std::size_t i = 0; i < layout.commands.size(); ++i) {
      const auto action = hit(Screen::Village, layout.commands[i]);
      REQUIRE(action);
      CHECK(action->kind == village_actions[i]);
    }
    const auto village_back = hit(Screen::Village, layout.village.back);
    REQUIRE(village_back);
    CHECK(village_back->kind == ActionKind::Back);
    const std::array screens{Screen::Dialogue, Screen::Recruitment, Screen::Objectives};
    const std::array lists{layout.choices, layout.recruits, layout.goals};
    for (std::size_t i = 0; i < screens.size(); ++i) {
      const auto screen = screens[i];
      const auto& list = lists[i];
      const auto back = hit(screen, list.back);
      const auto previous = hit(screen, list.pages.previous);
      const auto next = hit(screen, list.pages.next);
      REQUIRE(back);
      REQUIRE(previous);
      REQUIRE(next);
      CHECK(back->kind == ActionKind::Back);
      CHECK(previous->kind == ActionKind::PreviousPage);
      CHECK(next->kind == ActionKind::NextPage);
      CHECK_FALSE(hit(screen, list.pages.previous, story_page_size, false, true));
      CHECK_FALSE(hit(screen, list.pages.next, story_page_size, true, false));
      CHECK(list.back.w == canvas.w - 2 * theme::screen_padding);
      for (std::size_t j = 0; j < list.rows.size(); ++j) {
        const auto row = list.rows[j];
        CHECK(row.w > 0);
        CHECK(row.h > 0);
        CHECK_FALSE(hit(screen, row, j));
        const auto action = hit(screen, row);
        if (screen == Screen::Objectives) {
          CHECK_FALSE(action);
        } else {
          REQUIRE(action);
          CHECK(action->kind == (screen == Screen::Dialogue ? ActionKind::StoryChoice : ActionKind::ClaimRecruit));
          CHECK(action->party == j);
        }
      }
    }
  }
}
