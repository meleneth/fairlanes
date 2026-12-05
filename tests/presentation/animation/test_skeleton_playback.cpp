#include "fl/presentation/animation/playback.hpp"

#include "battlefield_rigs.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <iterator>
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
  AnimationSystem animation{registry,
                            [this](const MarkerReached& marker) { markers.push_back(marker); }};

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
  REQUIRE(coarse.markers.size() == 1);
  REQUIRE(detailed.markers.size() == 1);
  CHECK(coarse.markers.front().marker == "follow_through");
  CHECK(coarse.markers.front().time == Approx(detailed.markers.front().time));
  coarse.animation.evaluate(10000);
  CHECK(coarse.playback(a).role() == Role::Idle);
  CHECK(coarse.markers.size() == 1);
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
  REQUIRE(scene.playback(actor).additive.size() == 1);
  CHECK(scene.playback(actor).additive.front().start == Approx(0.12));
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
  CHECK(scene.playback(actor).additive.front().clip == nullptr);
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
  REQUIRE(scene.playback(actor).additive.front().clip);
  const auto with_layer = scene.mesh(actor, "head");
  scene.animation.stop_additive(actor, "impact", 0.08);
  scene.animation.evaluate(0.08);
  CHECK_FALSE(scene.playback(actor).additive.front().clip);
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
