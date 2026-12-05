#include <algorithm>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "fl/grand_central.hpp"
#include "fl/primitives/encounter_builder.hpp"
#include "fl/regression/session.hpp"
#include "mobile/battlefield_lifecycle.hpp"
#include "mobile/battlefield_models.hpp"

namespace {
using namespace fl::mobile;
using namespace fl::presentation;
using fl::events::PartyEvent;
using fl::loot::EquipmentSlot;

PresentationStamp stamp(const fl::GrandCentral& world) {
  return {world.world_clock().elapsed_beats(), world.animation_seconds()};
}

SessionContext session_for(fl::GrandCentral& world) {
  auto account = world.account_context(0);
  auto& data = account.account_data();
  const auto now = [&world] { return stamp(world); };
  auto& visual = account.reg().ctx().emplace<CombatVisualEvents>(now);
  return {{account.reg(), data},
          SessionIntents{world.session_bus()},
          world.world_clock(),
          nullptr,
          {},
          {},
          [&data](std::size_t index) -> PartyInteraction {
            auto& bus = data.party(index).party_bus();
            return {PartyIntents{bus}, PartyOutcomes{bus}};
          },
          [] { return false; },
          visual.observe(),
          RaidOutcomes{data.raid_bus()}, now};
}

entt::entity part(const BattlefieldModels& models, entt::entity actor, std::string_view name) {
  for (auto id : models.parts(actor))
    if (models.registry().get<ModelPart>(id).id == name) return id;
  return entt::null;
}
} // namespace

TEST_CASE("Battlefield opening and encounter notifications own the visible pose lifetime",
          "[mobile][animation][events]") {
  fl::GrandCentral world{1, 2, 1};
  const auto session = session_for(world);
  auto account = world.account_context(0);
  auto party = account.party_context(0);
  const auto hero = party.party_data().members().front().member_id();
  const auto offscreen = account.account_data().party(1).members().front().member_id();

  BattlefieldModels models;
  BattlefieldLifecycle lifecycle;
  lifecycle.open(session, 0);
  lifecycle.apply(models);
  REQUIRE(models.contains(hero));
  REQUIRE_FALSE(models.contains(offscreen));
  REQUIRE(models.playback(hero));
  CHECK(models.registry().view<skeletal::SkeletonPose>().size() == 1);

  auto& encounter =
      fl::primitives::EncounterBuilder{party}.one_on_one(fl::monster::MonsterKind::GrassWolf);
  const auto wolf = encounter.attackers().members().front();
  CHECK_FALSE(models.contains(wolf));
  record_combat_visual_event(account.reg(),
                             fl::events::SkillCastStarted{wolf, fl::skills::SkillId::Bite});
  record_combat_visual_event(account.reg(),
                             fl::events::SkillCastStarted{hero, fl::skills::SkillId::Thump});
  lifecycle.apply(models);
  REQUIRE(models.contains(wolf));
  REQUIRE(models.playback(wolf));
  CHECK(models.playback(wolf)->role() == skeletal::Role::Attack);
  CHECK(models.playback(hero)->role() == skeletal::Role::Attack);
  const auto old_wolf_root = models.presentation_root(wolf);
  const auto old_wolf_body = part(models, wolf, "body");
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(old_wolf_body));

  int removed = 0;
  auto subscription = models.observe_removal([&](const auto& event) {
    CHECK(event.actor == wolf);
    ++removed;
  });
  party.party_data().summon_to_raid();
  record_combat_visual_event(account.reg(), CombatantRevived{wolf});
  lifecycle.apply(models);
  CHECK(removed == 1);
  CHECK_FALSE(models.contains(wolf));
  CHECK_FALSE(models.registry().valid(old_wolf_root));
  CHECK_FALSE(models.registry().valid(old_wolf_body));
  REQUIRE(models.playback(hero));
  CHECK(models.playback(hero)->role() == skeletal::Role::Idle);
  CHECK(models.registry().view<skeletal::SkeletonPose>().size() == 1);

  lifecycle.close();
  models.reset();
  CHECK(models.registry().view<skeletal::SkeletonPose>().empty());
}

TEST_CASE("Battlefield subscriptions reconnect once and receive both sides of roster transfers",
          "[mobile][animation][events]") {
  fl::GrandCentral world{1, 2, 1};
  const auto session = session_for(world);
  auto account = world.account_context(0);
  auto& source = account.account_data().party(0);
  const auto hero = source.members().front().member_id();

  struct Receiver {
    int assigned{}, removed{}, received{};
    void assign(const ModelAssignment&, PresentationStamp) {
      ++assigned;
    }
    void remove(entt::entity) {
      ++removed;
    }
    void begin_encounter(std::string_view) {}
    void end_encounter(PresentationStamp) {}
    void celebrate(PresentationStamp) {}
    void update_equipment(entt::entity, EquipmentSlot, const EquipmentAppearance&) {}
    void receive(const StampedCombatVisualEvent&) {
      ++received;
    }
  } source_view, destination_view;

  BattlefieldLifecycle source_scene;
  source_scene.open(session, 0);
  source_scene.open(session, 0);
  {
    BattlefieldLifecycle destination_scene;
    destination_scene.open(session, 1);
    destination_scene.open(session, 1);
    REQUIRE(account.account_data().request_roster_transfer(account, hero, 1));
    record_combat_visual_event(account.reg(), CombatantRevived{hero});
    source_scene.apply(source_view);
    destination_scene.apply(destination_view);
    CHECK(source_view.assigned == 1);
    CHECK(source_view.removed == 1);
    CHECK(source_view.received == 1);
    CHECK(destination_view.assigned == 2);
    CHECK(destination_view.received == 1);
  }
  source_scene.close();
  source.party_bus().emit(PartyEvent{fl::events::MemberJoined{hero}});
  record_combat_visual_event(account.reg(), CombatantDied{hero});
  source_scene.apply(source_view);
  CHECK(source_view.assigned == 1);
  CHECK(source_view.received == 1);
  CHECK(destination_view.received == 1);
}

TEST_CASE("Equipment replacement preserves unrelated attachments and active sampling resources",
          "[mobile][animation][equipment]") {
  BattlefieldModels models;
  constexpr auto actor = static_cast<entt::entity>(5);
  EquipmentAppearance appearance;
  appearance.mainhand = HandVisual::Blade;
  appearance.offhand = HandVisual::Shield;
  models.assign({actor, false, true, false, {}, appearance}, {});
  const auto root = models.presentation_root(actor);
  const auto sword = part(models, actor, "sword");
  const auto shield = part(models, actor, "shield");
  const auto head = part(models, actor, "head");
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(sword));
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(shield));
  models.receive({{1, 0.08}, 0, fl::events::SkillCastStarted{actor, fl::skills::SkillId::Thump}});
  models.evaluate({3, 0.25});
  const auto* context = models.registry().get<skeletal::SkeletonPose>(root).base.context.get();
  const auto start = models.playback(actor)->base.start;

  appearance.mainhand = HandVisual::Staff;
  appearance.offhand = HandVisual::Empty; // this slot has no matching event
  models.update_equipment(actor, EquipmentSlot::mainhand, appearance);
  const auto staff = part(models, actor, "staff");
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(staff));
  CHECK_FALSE(models.registry().valid(sword));
  CHECK(part(models, actor, "shield") == shield);
  CHECK(part(models, actor, "head") == head);
  CHECK(models.registry().get<skeletal::SkeletonPose>(root).base.context.get() == context);
  CHECK(models.playback(actor)->base.start == start);
  CHECK(models.playback(actor)->role() == skeletal::Role::Attack);

  models.update_equipment(actor, EquipmentSlot::offhand, appearance);
  CHECK_FALSE(models.registry().valid(shield));
  CHECK(part(models, actor, "staff") == staff);
}

TEST_CASE("Replacing a model invalidates previous part handles and supports reused source indices",
          "[mobile][animation][events]") {
  BattlefieldModels models;
  auto source = entt::registry{};
  const auto actor = source.create();
  models.assign({actor, true, true, false, fl::monster::MonsterKind::GrassWolf, {}}, {});
  const auto body = part(models, actor, "body");
  REQUIRE(models.playback(actor));
  models.assign({actor, true, true, false, fl::monster::MonsterKind::FieldMouse, {}}, {1, 0.08});
  CHECK_FALSE(models.registry().valid(body));
  REQUIRE(models.playback(actor));
  CHECK(models.registry().all_of<skeletal::BoneAttachment>(part(models, actor, "body")));

  models.remove(actor);
  source.destroy(actor);
  const auto recycled = source.create();
  REQUIRE(entt::to_entity(recycled) == entt::to_entity(actor));
  models.assign({recycled, true, true, false, fl::monster::MonsterKind::GrassWolf, {}}, {2, 0.16});
  models.receive({{3, 0.25}, 0, CombatantDied{actor}});
  CHECK_FALSE(models.contains(actor));
  REQUIRE(models.playback(recycled));
  CHECK(models.playback(recycled)->role() == skeletal::Role::Idle);
}

TEST_CASE("Seeded combat recording is identical with and without skeletal presentation",
          "[mobile][animation][regression]") {
  const auto duel = [](bool animated) {
    fl::regression::Options options{"woodland_mouse_duel", 42, 1200};
    fl::GrandCentral world{1,     1,     fl::regression::party_size_for(options.fixture),
                           false, false, options.seed,
                           false, false, options.tower_balance};
    fl::regression::Session fight{options,
                                  {world.account_context(0), world.world_clock(),
                                   [&world] { world.advance_beat(); },
                                   [&world] { world.innervate_event_system(false); }}};
    std::optional<BattlefieldModels> models;
    BattlefieldLifecycle scene;
    if (animated) {
      models.emplace();
      scene.open(session_for(world), 0);
      scene.apply(*models);
      REQUIRE(!models->visible(false).empty());
      REQUIRE(models->playback(models->visible(false).front()));
    }
    while (!fight.finished()) {
      fight.advance_beat();
      if (models && (fight.beats() % 11 == 0 || fight.finished())) {
        scene.apply(*models);
        models->evaluate(stamp(world));
      }
    }
    REQUIRE(fight.outcome() == "hero_victory");
    return fight.recording();
  };
  const auto baseline = duel(false);
  const auto animated = duel(true);
  REQUIRE(animated.at("events") == baseline.at("events"));
  REQUIRE(animated.at("result") == baseline.at("result"));
  REQUIRE(animated.at("regression_telemetry") == baseline.at("regression_telemetry"));
}

TEST_CASE("A deferred battlefield frame keeps occurrence times and resamples within a beat",
          "[mobile][animation][clock]") {
  using Catch::Approx;
  fl::GrandCentral world{1, 1, 1};
  const auto session = session_for(world);
  auto account = world.account_context(0);
  const auto hero = account.account_data().party(0).members().front().member_id();
  BattlefieldModels models;
  BattlefieldLifecycle lifecycle;
  lifecycle.open(session, 0);
  auto send = [&](double seconds) { session.events.publish(fl::events::WallTimeElapsed{seconds}); };

  send(0.02);
  record_combat_visual_event(account.reg(), fl::events::SkillCastStarted{hero, fl::skills::SkillId::Thump});
  send(0.02);
  record_combat_visual_event(account.reg(), CombatantDamaged{hero, 1});
  send(0.02);
  lifecycle.apply(models);
  models.evaluate(session.presentation_now());
  REQUIRE(models.playback(hero));
  const auto& playback = *models.playback(hero);
  REQUIRE(playback.base.clip);
  const auto impact = std::ranges::find_if(playback.additive, [](const auto& layer) {
    return layer.clip && layer.clip->layer == "impact";
  });
  REQUIRE(impact != playback.additive.end());
  CHECK(playback.base.start == Approx(0.02));
  CHECK(impact->start == Approx(0.04));
  const auto evaluate_weapon = [&] {
    const auto shoulder = part(models, hero, "right_arm");
    REQUIRE(shoulder != entt::null);
    return skeletal::point(models.project(shoulder, models.occupant(hero), false, {}, false)
                               .rigid.position, {0, 1, 0});
  };
  const auto first = evaluate_weapon();
  const auto revision = models.pose_revision();
  models.evaluate(session.presentation_now());
  CHECK(models.pose_revision() == revision);
  send(0.02);
  REQUIRE(session.clock.elapsed_beats() == 0);
  models.evaluate(session.presentation_now());
  CHECK(models.pose_revision() != revision);
  CHECK(evaluate_weapon() != first);
}

TEST_CASE("Battlefield events select anatomical actions and equipment motion", "[mobile][animation][events]") {
  BattlefieldModels models;
  entt::registry source;
  const auto hero = source.create();
  const auto scorpion = source.create();
  EquipmentAppearance gear;
  gear.mainhand = HandVisual::Axe;
  models.assign({hero, false, true, false, std::nullopt, gear}, {});
  models.assign({scorpion, true, true, false, fl::monster::MonsterKind::SandScorpion, {}}, {});

  using fl::events::SkillCastStarted;
  using fl::skills::SkillId;
  models.receive({{1, 0.02}, 0, SkillCastStarted{hero, SkillId::Thump}});
  models.receive({{1, 0.02}, 1, SkillCastStarted{scorpion, SkillId::VenomNeedle}});
  CHECK(models.playback(hero)->base.clip->id() == "humanoid_axe");
  CHECK(models.playback(scorpion)->base.clip->id() == "scorpion_ranged");

  models.receive({{2, 0.04}, 2, AttackMissed{scorpion}});
  models.receive({{2, 0.04}, 3, CombatantLevelledUp{hero}});
  for (const auto [actor, clip] : {std::pair{scorpion, "scorpion_evade"}, std::pair{hero, "humanoid_level_up"}})
    CHECK(std::ranges::any_of(models.playback(actor)->additive, [clip](const auto& cursor) {
      return cursor.clip && cursor.clip->id() == clip;
    }));

  models.celebrate({3, 0.06});
  models.end_encounter({3, 0.06});
  REQUIRE(models.contains(hero));
  CHECK(models.playback(hero)->base.clip->id() == "humanoid_victory");
  CHECK_FALSE(models.contains(scorpion));
}
