#include "fl/presentation/animation/playback.hpp"

#include "battlefield_rigs.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace fl::presentation::animation;
using Catch::Approx;

constexpr Transform identity{0, 0, 0, 0, 0, 0, 1, 1, 1, 1};

struct Scene {
  RigLibrary assets{battlefield_rigs};
  entt::registry registry;
  std::vector<MarkerReached> markers;
  std::vector<ClipCompleted> completions;
  AnimationSystem animation{registry, [this](const PlaybackEvent& event) {
                              if (const auto* marker = std::get_if<MarkerReached>(&event))
                                markers.push_back(*marker);
                              else
                                completions.push_back(std::get<ClipCompleted>(event));
                            }};

  [[nodiscard]] std::vector<MarkerReached> markers_named(std::string_view name) const {
    std::vector<MarkerReached> found;
    std::copy_if(markers.begin(), markers.end(), std::back_inserter(found),
                 [name](const MarkerReached& marker) { return marker.marker == name; });
    return found;
  }

  entt::entity actor(std::string_view model = "humanoid", bool alive = true) {
    const auto entity = registry.create();
    animation.assign(entity, assets.at(model), 0, alive);
    return entity;
  }

  Vector mesh(entt::entity entity, std::string_view joint, Vector center = {},
              bool socket_space = true, const Transform& offset = identity) const {
    const auto binding = animation.bind(entity, joint, offset, socket_space);
    return point(animation.attachment_matrix(binding, trs(center, {1, 1, 1})), {});
  }

  const ClipCursor& layer(entt::entity entity, std::string_view layer_name) const {
    const auto& rig = *registry.get<SkeletonRef>(entity).rig;
    const auto found = std::ranges::find(rig.additive_layers, layer_name);
    REQUIRE(found != rig.additive_layers.end());
    return playback(entity).additive.at(static_cast<std::size_t>(found - rig.additive_layers.begin()));
  }

  const AnimationPlayback& playback(entt::entity entity) const {
    return registry.get<AnimationPlayback>(entity);
  }
};

void near(Vector actual, Vector expected, float tolerance = 0.003F) {
  for (std::size_t index = 0; index < actual.size(); ++index)
    CHECK(actual[index] == Approx(expected[index]).margin(tolerance));
}

float distance(Vector a, Vector b) {
  return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}
} // namespace

TEST_CASE("embedded ozz assets retain joint hierarchy and authored bind placement", "[animation]") {
  Scene scene;
  const auto hero = scene.actor();
  near(scene.mesh(hero, "head"), {0, 1.31F, 0});
  near(scene.mesh(hero, "right_elbow"), {0.58F, 0.68F, 0});
  near(scene.mesh(hero, "weapon"), {0.80F, 0.70F, 0});
  near(scene.mesh(hero, "helmet", {0, 0.04F, 0.2F}), {0, 1.66F, 0.2F});
  const Vector old_mesh_center{0.80F, 1.03F, 0};
  near(scene.mesh(hero, "weapon", old_mesh_center, false), old_mesh_center);
  Transform offset = identity;
  offset[2] = 0.12F;
  near(scene.mesh(hero, "weapon", old_mesh_center, false, offset), {0.80F, 1.03F, 0.12F});
  near(scene.mesh(hero, "weapon", {0, 0.33F, 0}, true, offset), {0.80F, 1.03F, 0.12F});

  const auto wolf = scene.actor("wolf");
  near(scene.mesh(wolf, "body"), {0, 0.46F, 0});
  near(scene.mesh(wolf, "head"), {0, 0.61F, 0.54F});
  REQUIRE_THROWS_WITH(scene.assets.at("unavailable"), "missing animation rig unavailable");
  REQUIRE_THROWS_AS(RigLibrary(std::span<const unsigned char>{}), std::runtime_error);
}

TEST_CASE("rigid weapons rotate around the authored socket and share no mutable pose",
          "[animation]") {
  Scene scene;
  const auto attacker = scene.actor();
  const auto idle = scene.actor();
  const auto original_weapon = scene.mesh(attacker, "weapon", {0, 0.33F, 0});
  const auto original_socket = scene.mesh(attacker, "weapon");
  scene.animation.request(attacker, Attack{}, 0);
  scene.animation.evaluate(0.265);
  const auto socket = scene.mesh(attacker, "weapon");
  const auto weapon = scene.mesh(attacker, "weapon", {0, 0.33F, 0});
  CHECK(distance(weapon, original_weapon) > 0.25F);
  CHECK(distance(socket, original_socket) > 0.15F);
  CHECK(distance(weapon, socket) == Approx(0.33).margin(0.004));
  CHECK(scene.playback(idle).role() == Role::Idle);
  CHECK(scene.registry.get<SkeletonRef>(attacker).rig == scene.registry.get<SkeletonRef>(idle).rig);
  CHECK(scene.registry.get<SkeletonPose>(attacker).base.context.get() !=
        scene.registry.get<SkeletonPose>(idle).base.context.get());
}

TEST_CASE("looping, pausing and rate changes sample by elapsed presentation time", "[animation]") {
  Scene scene;
  const auto hero = scene.actor();
  const auto* idle = scene.playback(hero).base.clip;
  REQUIRE(idle);
  scene.animation.evaluate(0.6);
  near(scene.mesh(hero, "pelvis"), {-0.025F, 0.525F, 0});
  const auto before = scene.mesh(hero, "head");
  for (int frame = 0; frame < 20; ++frame) scene.animation.evaluate(0.6);
  near(scene.mesh(hero, "head"), before);
  const auto phase = scene.playback(hero).base.phase(0.6);
  scene.animation.speed(hero, 2., 0.6);
  CHECK(scene.playback(hero).base.phase(0.6) == Approx(phase));
  scene.animation.evaluate(0.9);
  CHECK(scene.playback(hero).base.phase(0.9) == Approx(0.5));
  const auto loop_at = 0.6 + (static_cast<double>(idle->motion.duration()) - 0.6) / 2.;
  scene.animation.evaluate(loop_at + 1e-7);
  CHECK(scene.playback(hero).base.phase(loop_at + 1e-7) == Approx(0.).margin(1e-5));
  near(scene.mesh(hero, "pelvis"), {0, 0.5F, 0});
  scene.animation.evaluate(loop_at + 0.3);
  near(scene.mesh(hero, "pelvis"), {-0.025F, 0.525F, 0});
}

TEST_CASE("transitions are continuous and skipped frames resolve clip completion", "[animation]") {
  Scene coarse;
  Scene detailed;
  const auto a = coarse.actor();
  const auto b = detailed.actor();
  auto fire = [](Scene& scene, entt::entity actor) {
    scene.animation.evaluate(0.1);
    const auto before = scene.mesh(actor, "weapon");
    scene.animation.request(actor, Attack{}, 0.1);
    scene.animation.evaluate(0.1);
    near(scene.mesh(actor, "weapon"), before);
  };
  fire(coarse, a);
  fire(detailed, b);
  for (int i = 11; i <= 81; ++i) detailed.animation.evaluate(i / 100.);
  coarse.animation.evaluate(0.81);
  CHECK(coarse.playback(a).role() == Role::Idle);
  CHECK(coarse.playback(a).base.start == Approx(0.62).margin(1e-5));
  near(coarse.mesh(a, "weapon"), detailed.mesh(b, "weapon"));
  const auto coarse_swing = coarse.markers_named("follow_through");
  const auto detailed_swing = detailed.markers_named("follow_through");
  REQUIRE(coarse_swing.size() == 1);
  REQUIRE(detailed_swing.size() == 1);
  CHECK(coarse_swing.front().time == Approx(detailed_swing.front().time));
  coarse.animation.evaluate(10000);
  CHECK(coarse.playback(a).role() == Role::Idle);
  CHECK(coarse.markers_named("follow_through").size() == 1);
  REQUIRE(coarse.completions.size() == 1);
  CHECK(coarse.completions.front().time == Approx(0.62));
}

TEST_CASE("masked hit reactions coexist with attacks and death preempts every layer",
          "[animation]") {
  Scene scene;
  const auto actor = scene.actor();
  const auto reference = scene.actor();
  scene.animation.request(actor, Attack{}, 0);
  scene.animation.request(reference, Attack{}, 0);
  scene.animation.request(actor, Hit{}, 0.12);
  scene.animation.request(actor, Hit{}, 0.16);
  scene.animation.evaluate(0.20);
  CHECK(scene.playback(actor).role() == Role::Attack);
  CHECK(scene.layer(actor, "impact").start == Approx(0.12));
  near(scene.mesh(actor, "left_foot"), scene.mesh(reference, "left_foot"));
  CHECK(distance(scene.mesh(actor, "head"), scene.mesh(reference, "head")) > 0.05F);
  scene.animation.request(actor, Cast{}, 0.20);
  scene.animation.request(actor, Attack{}, 0.20);
  CHECK(scene.playback(actor).role() == Role::Cast);
  scene.animation.request(actor, Die{}, 0.20);
  scene.animation.request(actor, Hit{}, 0.20);
  scene.animation.request(actor, Cast{}, 0.20);
  scene.animation.evaluate(10);
  CHECK(scene.playback(actor).role() == Role::Death);
  CHECK(scene.playback(actor).base.phase(10) == Approx(1.));
  CHECK(scene.layer(actor, "impact").clip == nullptr);
  scene.animation.request(actor, Revive{}, 10);
  scene.animation.evaluate(10.2);
  CHECK(scene.playback(actor).role() == Role::Idle);
}

TEST_CASE("model reassignment and entity recycling invalidate bound joints", "[animation]") {
  Scene scene;
  const auto actor = scene.actor();
  const auto binding = scene.animation.bind(actor, "weapon", identity, false);
  scene.animation.request(actor, Attack{}, 0);
  scene.animation.assign(actor, scene.assets.at("humanoid"), 0.1);
  CHECK(scene.playback(actor).role() == Role::Attack);
  scene.animation.assign(actor, scene.assets.at("wolf"), 0.1);
  CHECK(scene.playback(actor).role() == Role::Idle);
  REQUIRE_THROWS_AS(scene.animation.attachment_matrix(binding, Matrix::identity()),
                    std::logic_error);
  const auto wolf = scene.animation.bind(actor, "head", identity, false);
  scene.registry.destroy(actor);
  CHECK(scene.registry.view<AnimationPlayback>().empty());
  const auto replacement = scene.actor("wolf", false);
  CHECK(entt::to_entity(actor) == entt::to_entity(replacement));
  CHECK(actor != replacement);
  CHECK(scene.playback(replacement).role() == Role::Death);
  REQUIRE_THROWS_AS(scene.animation.attachment_matrix(wolf, Matrix::identity()), std::logic_error);
}

TEST_CASE("frozen status holds the sampled pose while the action clock keeps running",
          "[animation]") {
  Scene scene;
  const auto actor = scene.actor();
  scene.animation.request(actor, Attack{"humanoid_swing"}, 0);
  scene.animation.freeze(actor, true, 0.24);
  const auto held = scene.mesh(actor, "weapon");
  scene.animation.evaluate(1);
  near(scene.mesh(actor, "weapon"), held);
  CHECK(scene.playback(actor).role() == Role::Idle);
  scene.animation.freeze(actor, false, 1);
  scene.animation.evaluate(1.05);
  CHECK(distance(scene.mesh(actor, "weapon"), held) > 0.15F);
  REQUIRE_THROWS_AS(scene.animation.request(actor, Attack{"quadruped_lunge"}, 1.05),
                    std::invalid_argument);
  REQUIRE_THROWS_AS(scene.animation.request(actor, Cast{"humanoid_hit"}, 1.05),
                    std::invalid_argument);
}

TEST_CASE("a named overlay can be stopped and same-rig reassignment rejects stale bindings",
          "[animation]") {
  Scene scene;
  const auto actor = scene.actor();
  const auto bind = scene.animation.bind(actor, "helmet", identity, false);
  scene.animation.play_additive(actor, "humanoid_hit", 0);
  scene.animation.evaluate(0.08);
  REQUIRE(scene.layer(actor, "impact").clip);
  const auto with_layer = scene.mesh(actor, "head");
  scene.animation.stop_additive(actor, "impact", 0.08);
  scene.animation.evaluate(0.08);
  CHECK_FALSE(scene.layer(actor, "impact").clip);
  CHECK(distance(scene.mesh(actor, "head"), with_layer) > 0.03F);

  scene.animation.release(actor);
  scene.animation.assign(actor, scene.assets.at("humanoid"), 0.09);
  REQUIRE_THROWS_AS(scene.animation.attachment_matrix(bind, Matrix::identity()), std::logic_error);
}

TEST_CASE("renderer transforms handle facing, scale and normals in one world transform",
          "[animation]") {
  const auto world = actor_world({5, 2, 4}, {2, 1, 3}, -1);
  const RigidTransform rigid{world};
  near(point(rigid.position, {1, 1, 1}), {3, 3, 1});
  near(rigid.normal({1, 1, 0}), {-0.447214F, 0.894427F, 0});
}

TEST_CASE("an incompatible embedded rig version produces a diagnostic", "[animation]") {
  auto bytes = std::vector<unsigned char>(std::begin(battlefield_rigs), std::end(battlefield_rigs));
  bytes[5] ^= 1;
  REQUIRE_THROWS_WITH(RigLibrary(bytes), "incompatible Fairlanes rig archive version");
}

TEST_CASE("Synthetic frame cadences sample the same blended pose at the same time",
          "[animation][clock]") {
  const auto play = [](std::span<const Time> frames) {
    Scene scene;
    const auto hero = scene.actor();
    scene.animation.request(hero, Attack{}, 0.10);
    scene.animation.request(hero, Hit{}, 0.16);
    scene.animation.speed(hero, 2., 0.20);
    scene.animation.speed(hero, 0.5, 0.24);
    for (const auto time : frames) scene.animation.evaluate(time);
    scene.animation.evaluate(0.33);
    return scene.mesh(hero, "weapon", {0, 0.33F, 0});
  };
  const auto coarse = play({});
  for (const int fps : {12, 30, 60, 144}) {
    std::vector<Time> frames;
    for (int frame = 1; frame / static_cast<double>(fps) < 0.09; ++frame)
      frames.push_back(0.24 + frame / static_cast<double>(fps));
    near(play(frames), coarse);
  }
  const Time irregular[]{0.241, 0.258, 0.266, 0.307};
  near(play(irregular), coarse);
}

TEST_CASE("Switching speed preserves phase and active blend progress", "[animation][clock]") {
  Scene scene;
  const auto hero = scene.actor();
  scene.animation.request(hero, Attack{}, 0.10);
  scene.animation.request(hero, Hit{}, 0.11);
  scene.animation.evaluate(0.12);
  const auto before = scene.mesh(hero, "weapon");
  const auto base_phase = scene.playback(hero).base.phase(0.12);
  const auto hit_phase = scene.layer(hero, "impact").phase(0.12);
  scene.animation.speed(hero, 3., 0.12);
  CHECK(scene.playback(hero).base.phase(0.12) == Approx(base_phase));
  CHECK(scene.layer(hero, "impact").phase(0.12) == Approx(hit_phase));
  CHECK(scene.playback(hero).blend_elapsed(0.12) == Approx(0.02));
  scene.animation.evaluate(0.12);
  near(scene.mesh(hero, "weapon"), before);
  scene.animation.evaluate(0.13);
  CHECK(scene.playback(hero).blend_elapsed(0.13) == Approx(0.05));

  const auto fast = scene.mesh(hero, "weapon");
  scene.animation.speed(hero, 0.5, 0.13);
  scene.animation.evaluate(0.13);
  near(scene.mesh(hero, "weapon"), fast);
  CHECK(scene.playback(hero).blend_elapsed(0.14) == Approx(0.055));
}

TEST_CASE("One delayed frame emits crossed completions once in logical order",
          "[animation][clock]") {
  Scene scene;
  const auto hero = scene.actor();
  scene.animation.request(hero, Attack{}, 0.10);
  scene.animation.request(hero, Hit{}, 0.14);
  const auto& state = scene.playback(hero);
  const auto attack_id = state.base.instance;
  const auto attack_due = state.base.deadline();
  const auto hit_id = scene.layer(hero, "impact").instance;
  const auto hit_due = scene.layer(hero, "impact").deadline();
  scene.animation.evaluate(0.83);
  scene.animation.evaluate(0.83);
  REQUIRE(scene.completions.size() == 2);
  CHECK(scene.completions[0].instance == hit_id);
  CHECK(scene.completions[0].time == Approx(hit_due));
  CHECK(scene.completions[1].instance == attack_id);
  CHECK(scene.completions[1].time == Approx(attack_due));
  CHECK(state.role() == Role::Idle);
  CHECK(state.base.start == Approx(attack_due));
  CHECK_FALSE(scene.layer(hero, "impact").clip);
  const auto flinch =
      std::find_if(scene.markers.begin(), scene.markers.end(),
                   [](const MarkerReached& marker) { return marker.marker == "flinch_peak"; });
  const auto swing =
      std::find_if(scene.markers.begin(), scene.markers.end(),
                   [](const MarkerReached& marker) { return marker.marker == "follow_through"; });
  REQUIRE(flinch != scene.markers.end());
  REQUIRE(swing != scene.markers.end());
  CHECK(flinch < swing);
  CHECK(flinch->time == Approx(0.215));
  CHECK(swing->time == Approx(0.365));
}

TEST_CASE("Interrupted and removed cursors cannot emit stale events", "[animation][clock]") {
  Scene scene;
  const auto hero = scene.actor();
  scene.animation.request(hero, Attack{}, 0.10);
  const auto swing = scene.playback(hero).base.instance;
  scene.animation.request(hero, Cast{}, 0.17);
  const auto cast = scene.playback(hero).base.instance;
  scene.animation.request(hero, Die{}, 0.30);
  const auto death = scene.playback(hero).base.instance;
  REQUIRE(swing != cast);
  REQUIRE(cast != death);
  scene.animation.evaluate(2);
  scene.animation.evaluate(3);
  REQUIRE(scene.completions.size() == 1);
  CHECK(scene.completions.front().instance == death);
  CHECK(scene.markers_named("follow_through").empty());

  scene.animation.request(hero, Revive{}, 3.);
  scene.animation.request(hero, Attack{}, 3.1);
  scene.registry.destroy(hero);
  scene.animation.evaluate(30.);
  CHECK(scene.completions.size() == 1);
  CHECK(scene.markers_named("follow_through").empty());
}

TEST_CASE("Loop marker batches preserve skipped crossings at bounded cost", "[animation][clock]") {
  Scene scene;
  const auto hero = scene.actor();
  const auto& cursor = scene.playback(hero).base;
  const auto duration = static_cast<Time>(cursor.clip->motion.duration());
  scene.animation.evaluate(0);
  scene.animation.evaluate(duration);
  scene.animation.evaluate(duration);
  auto cycles = scene.markers_named("breath_cycle");
  REQUIRE(cycles.size() == 2);
  CHECK(cycles[0].time == Approx(0.));
  CHECK(cycles[1].time == Approx(duration));

  constexpr Time loops = 10'000;
  scene.animation.evaluate(loops * duration + 0.01);
  cycles = scene.markers_named("breath_cycle");
  REQUIRE(cycles.size() == 3);
  CHECK(cycles.back().time == Approx(2 * duration));
  CHECK(cycles.back().last_time == Approx(loops * duration));
  CHECK(cycles.back().period == Approx(duration));
  CHECK(scene.markers_named("breath_peak").size() == 2);
  CHECK(scene.completions.empty());
}

TEST_CASE("Marker and completion times survive retiming between frames", "[animation][clock]") {
  Scene scene;
  const auto hero = scene.actor();
  scene.animation.request(hero, Attack{}, 0.10);
  const auto instance = scene.playback(hero).base.instance;
  const auto duration = scene.playback(hero).base.clip->motion.duration();
  scene.animation.speed(hero, 2., 0.20);
  scene.animation.evaluate(0.28);
  CHECK(scene.markers_named("follow_through").empty());
  scene.animation.evaluate(0.31);
  const auto markers = scene.markers_named("follow_through");
  REQUIRE(markers.size() == 1);
  CHECK(markers.front().instance == instance);
  CHECK(markers.front().time == Approx(0.2825));
  scene.animation.evaluate(1.);
  REQUIRE(scene.completions.size() == 1);
  CHECK(scene.completions.front().instance == instance);
  CHECK(scene.completions.front().time == Approx(0.20 + (duration - 0.10) / 2.));
  CHECK(scene.playback(hero).base.start == Approx(scene.completions.front().time));
}

TEST_CASE("Victory and level-up survive cleanup and combat interrupts celebration", "[animation]") {
  Scene scene;
  const auto actor = scene.actor();
  scene.animation.request(actor, Attack{"humanoid_axe"}, 0.);
  scene.animation.play_additive(actor, "humanoid_level_up", 0.1);
  scene.animation.request(actor, Celebrate{"humanoid_victory"}, 0.1);
  scene.animation.end_encounter(actor, 0.1);
  REQUIRE(scene.playback(actor).base.clip->id() == "humanoid_victory");
  REQUIRE(scene.layer(actor, "milestone").clip);
  const auto before = [&] {
    scene.animation.evaluate(0.21);
    return scene.mesh(actor, "weapon");
  }();
  scene.animation.request(actor, Cast{"humanoid_bow"}, 0.21);
  scene.animation.evaluate(0.21);
  REQUIRE(scene.playback(actor).base.clip->id() == "humanoid_bow");
  const auto after = scene.mesh(actor, "weapon");
  // The continuing additive layer is applied over the preserved outgoing base.
  near(before, after);
  scene.animation.request(actor, Die{}, 0.33);
  CHECK_FALSE(scene.layer(actor, "milestone").clip);
  scene.animation.request(actor, Revive{"humanoid_revive"}, 1.);
  REQUIRE(scene.playback(actor).base.clip->id() == "humanoid_revive");
  scene.animation.evaluate(2.);
  CHECK(scene.playback(actor).role() == Role::Idle);
}

TEST_CASE("Seeded idle offsets select stable independent poses", "[animation]") {
  Scene scene;
  const auto& rig = scene.assets.at("boar");
  const auto* alert = rig.find("boar_alert");
  REQUIRE(alert);
  const auto first = scene.registry.create();
  const auto second = scene.registry.create();
  scene.animation.assign(first, rig, 0., true, {alert, 0.40});
  scene.animation.assign(second, rig, 0., true, {nullptr, 0.71});
  CHECK(scene.playback(first).base.clip == alert);
  CHECK(scene.playback(first).base.phase(0.) == Approx(0.40));
  CHECK(scene.playback(second).base.phase(0.) == Approx(0.71));
  CHECK(distance(scene.mesh(first, "neck"), scene.mesh(second, "neck")) > 0.001F);
}

TEST_CASE("A committed cast finish permits the next attack during visual follow-through",
          "[animation][events]") {
  Scene scene;
  const auto actor = scene.actor();
  scene.animation.request(actor, Cast{"humanoid_support"}, 0.);
  scene.animation.request(actor, Attack{"humanoid_axe"}, 0.1);
  CHECK(scene.playback(actor).base.clip->id() == "humanoid_support");
  scene.animation.request(actor, ActionEnded{}, 0.15);
  CHECK(scene.playback(actor).base.clip->id() == "humanoid_support");
  scene.animation.request(actor, Attack{"humanoid_axe"}, 0.16);
  CHECK(scene.playback(actor).base.clip->id() == "humanoid_axe");
}
