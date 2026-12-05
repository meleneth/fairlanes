#include <catch2/catch_test_macros.hpp>
#include "fl/presentation/combat_animation_timeline.hpp"

namespace {
using namespace fl::presentation;
using fl::skills::SkillId;
}

TEST_CASE("Combat pose is independent of sampling and advancement cadence", "[presentation][animation]") {
  CombatAnimationTimeline incremental;
  CombatAnimationTimeline batched;
  constexpr auto actor = static_cast<entt::entity>(1);
  incremental.add(actor, true, 0);
  batched.add(actor, true, 0);
  const StampedCombatVisualEvent cast{{10, 0.}, 0, fl::events::SkillCastStarted{actor, SkillId::Thump}};
  const StampedCombatVisualEvent execution{{15, 0.}, 1, SkillExecutionReached{actor, entt::null, SkillId::Thump}};
  incremental.consume(cast);
  batched.consume(cast);
  for (std::uint64_t beat = 11; beat < 15; ++beat) {
    incremental.advance_to(beat);
    REQUIRE(incremental.sample(actor) == incremental.sample(actor));
  }
  incremental.consume(execution);
  batched.consume(execution);
  REQUIRE(incremental.sample(actor) == batched.sample(actor));
  REQUIRE(incremental.sample(actor).swing > 0.0F);
  for (std::uint64_t beat = 16; beat <= 19; ++beat)
    incremental.advance_to(beat);
  batched.advance_to(19);
  REQUIRE(incremental.sample(actor) == batched.sample(actor));
  incremental.advance_to(30);
  batched.advance_to(30);
  REQUIRE(incremental.sample(actor) == CombatPose{});
  REQUIRE(incremental.sample(actor) == batched.sample(actor));
}

TEST_CASE("Combat animation cancellation does not fabricate an execution", "[presentation][animation]") {
  CombatAnimationTimeline timeline;
  constexpr auto actor = static_cast<entt::entity>(1);
  timeline.add(actor, true, 0);
  timeline.consume({{10, 0.}, 0, fl::events::SkillCastStarted{actor, SkillId::Thump}});
  timeline.advance_to(13);
  REQUIRE(timeline.sample(actor).swing < 0.0F);
  timeline.consume({{14, 0.}, 1, fl::events::SkillCastFinished{actor}});
  REQUIRE(timeline.sample(actor) == CombatPose{});
}

TEST_CASE("Combat animation lifecycle resolves same-beat events in emission order", "[presentation][animation]") {
  CombatAnimationTimeline timeline;
  constexpr auto actor = static_cast<entt::entity>(1);
  timeline.add(actor, true, 0);
  timeline.consume({{10, 0.}, 0, CombatantDied{actor}});
  timeline.advance_to(16);
  REQUIRE(timeline.sample(actor).collapse == 1.0F);
  timeline.consume({{16, 0.}, 1, CombatantRevived{actor}});
  REQUIRE(timeline.sample(actor) == CombatPose{});
  timeline.consume({{16, 0.}, 2, fl::events::SkillCastStarted{actor, SkillId::Thump}});
  timeline.consume({{16, 0.}, 3, CombatantDied{actor}});
  timeline.advance_to(22);
  REQUIRE(timeline.sample(actor).collapse == 1.0F);
}
