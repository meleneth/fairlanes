#include <algorithm>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "fl/ecs/systems/take_damage.hpp"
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
void inspect(BattlefieldModels& models, const SessionContext& session, entt::entity actor) {
  auto details = read_inspection_details(session.account, actor);
  REQUIRE(details);
  REQUIRE(models.inspect(actor, std::move(*details)));
}

void observe(BattlefieldLifecycle& lifecycle, const SessionContext& session, BattlefieldModels& models) {
  lifecycle.open(session, 0, [&models](auto actor) { return models.inspects_source(actor); });
  lifecycle.apply(models);
}

void kill(fl::primitives::EncounterData& encounter, entt::entity attacker, entt::entity target) {
  auto hit = fl::context::AttackCtx::make_attack(encounter.context(), attacker, target);
  hit.damage().physical = 1000;
  REQUIRE(fl::ecs::systems::TakeDamage::commit(hit) > 0);
}

skeletal::Vector portrait_origin(const BattlefieldModels& models, entt::entity part_id, bool hostile) {
  const auto mesh = models.project(part_id, models.inspection_occupant(), hostile, {}, true);
  return skeletal::point(mesh.rigid.position, {});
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
    void refresh_inspection(entt::entity, InspectionDetails, const EquipmentAppearance&) {}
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

TEST_CASE("Seeded combat recording is identical with and without retained inspection",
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
      const auto session = session_for(world);
      observe(scene, session, *models);
      REQUIRE(!models->visible(false).empty());
      REQUIRE(models->playback(models->visible(false).front()));
      REQUIRE(!models->visible(true).empty());
      inspect(*models, session, models->visible(true).front());
    }
    while (!fight.finished()) {
      fight.advance_beat();
      if (models && (fight.beats() % 11 == 0 || fight.finished())) {
        scene.apply(*models);
        models->evaluate(stamp(world));
      }
    }
    REQUIRE(fight.outcome() == "hero_victory");
    if (models) {
      REQUIRE(models->inspection_details());
      CHECK_FALSE(models->inspection_occupant().alive);
      REQUIRE(models->registry().all_of<skeletal::SkeletonPose>(models->inspection_occupant().presentation));
    }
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
    REQUIRE(shoulder != static_cast<entt::entity>(entt::null));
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

TEST_CASE("A selected player shares the battlefield death pose and revives in place",
          "[mobile][inspection][animation][events]") {
  using Catch::Approx;
  fl::GrandCentral world{1, 1, 1};
  const auto session = session_for(world);
  auto account = world.account_context(0);
  auto party = account.party_context(0);
  const auto hero = party.party_data().members().front().member_id();
  auto& encounter = fl::primitives::EncounterBuilder{party}.one_on_one(fl::monster::MonsterKind::GrassWolf);
  const auto wolf = encounter.attackers().members().front();

  BattlefieldModels models;
  BattlefieldLifecycle lifecycle;
  observe(lifecycle, session, models);
  inspect(models, session, hero);
  const auto root = models.inspection_occupant().presentation;
  const auto head = part(models, hero, "head");
  REQUIRE(models.registry().valid(head));
  const auto& original_pose = models.registry().get<skeletal::SkeletonPose>(root);
  const auto* sampler = original_pose.base.context.get();
  const auto name = models.inspection_details()->stats.name_;

  kill(encounter, wolf, hero);
  lifecycle.apply(models);
  REQUIRE(models.contains(hero));
  REQUIRE(models.inspection_details());
  CHECK(models.inspection_details()->stats.name_ == name);
  CHECK(models.inspection_details()->stats.hp_ == 0);
  REQUIRE(models.playback(hero));
  CHECK(models.playback(hero)->role() == skeletal::Role::Death);

  models.evaluate({2, 0.19});
  const auto death_frame = portrait_origin(models, head, false);
  const auto battlefield_head = models.project(head, models.occupant(hero), false, {}, false);
  CHECK(skeletal::point(battlefield_head.rigid.position, {}) == death_frame);
  CHECK(models.occupant(hero).presentation == root);
  CHECK(models.inspection_occupant().presentation == root);
  CHECK(models.pose_sample_time(hero) == Approx(0.19));
  const auto revision = models.pose_revision();
  models.evaluate({2, 0.19});
  CHECK(models.pose_revision() == revision);
  CHECK(models.registry().view<skeletal::SkeletonPose>().size() == 2);

  models.evaluate({10, 0.81});
  REQUIRE(models.playback(hero)->base.completed);
  const auto terminal = portrait_origin(models, head, false);
  CHECK(terminal != death_frame);
  models.evaluate({13, 1.04});
  CHECK(portrait_origin(models, head, false) == terminal);

  party.bus().emit(PartyEvent{fl::events::PartyRevitalizeRequested{}});
  lifecycle.apply(models);
  CHECK(models.inspection_details()->stats.hp_ > 0);
  CHECK(models.inspection_occupant().alive);
  CHECK(models.inspection_occupant().presentation == root);
  REQUIRE(models.playback(hero)->base.clip);
  CHECK(models.playback(hero)->base.clip->id() == "humanoid_revive");
  models.evaluate({26, 2.1});
  CHECK(models.playback(hero)->role() == skeletal::Role::Idle);
  CHECK(models.registry().get<skeletal::SkeletonPose>(root).base.context.get() == sampler);
}

TEST_CASE("Monster retirement drains ahead of encounter replacement without destroying selected parts",
          "[mobile][inspection][animation][events]") {
  using Catch::Approx;
  fl::GrandCentral world{1, 1, 1};
  const auto session = session_for(world);
  auto account = world.account_context(0);
  auto party = account.party_context(0);
  const auto hero = party.party_data().members().front().member_id();
  auto& encounter = fl::primitives::EncounterBuilder{party}.one_on_one(fl::monster::MonsterKind::GrassWolf);
  const auto wolf = encounter.attackers().members().front();
  using fl::skills::SkillId;
  account.account_data().discoveries().witness(SkillId::Bite, fl::monster::MonsterKind::GrassWolf);

  BattlefieldModels models;
  BattlefieldLifecycle lifecycle;
  observe(lifecycle, session, models);
  inspect(models, session, wolf);
  const auto root = models.inspection_occupant().presentation;
  const auto head = part(models, wolf, "head");
  REQUIRE(models.registry().valid(head));
  const auto standing = portrait_origin(models, head, true);
  const auto texture = models.registry().get<ModelMaterial>(head).texture;
  const auto name = models.inspection_details()->stats.name_;
  const auto skills = models.inspection_details()->skills;
  REQUIRE_FALSE(skills.empty());

  std::vector<std::uint64_t> terminal_events;
  auto life = session.combat_visuals.subscribe<StampedCombatVisualEvent>([&](const auto& stamp) {
    if (visual_actor(stamp.event) != wolf) return;
    if (std::holds_alternative<CombatantDied>(stamp.event)) terminal_events.push_back(stamp.sequence);
    if (std::holds_alternative<CombatantRetiring>(stamp.event)) {
      CHECK(account.reg().valid(wolf));
      CHECK(account.reg().get<fl::ecs::components::Stats>(wolf).hp_ == 0);
      terminal_events.push_back(stamp.sequence);
    }
  });
  kill(encounter, hero, wolf);
  SECTION("Encounter completes normally") {
    party.party_data().leave_combat();
  }
  SECTION("An encounter is directly replaced") {
    REQUIRE(account.reg().valid(wolf));
  }
  auto& next = fl::primitives::EncounterBuilder{party}.one_on_one(fl::monster::MonsterKind::FieldMouse);
  REQUIRE_FALSE(account.reg().valid(wolf));
  REQUIRE(terminal_events.size() == 2);
  CHECK(terminal_events.front() < terminal_events.back());
  const auto mouse = next.attackers().members().front();
  REQUIRE(mouse != wolf);

  // Death, removal, retirement and replacement all accumulated before sampling.
  lifecycle.apply(models);
  CHECK_FALSE(models.contains(wolf));
  CHECK_FALSE(models.inspects_source(wolf));
  REQUIRE(models.contains(mouse));
  REQUIRE(models.inspection_details());
  CHECK(models.inspection_details()->stats.name_ == name);
  CHECK(models.inspection_details()->stats.hp_ == 0);
  CHECK(models.inspection_details()->skills == skills);
  CHECK(models.inspection_occupant().monster == fl::monster::MonsterKind::GrassWolf);
  CHECK(models.inspection_occupant().presentation == root);
  CHECK(models.registry().get<ModelMaterial>(head).texture == texture);
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(head));
  const auto& playback = models.registry().get<skeletal::AnimationPlayback>(root);
  CHECK(playback.role() == skeletal::Role::Death);
  CHECK_FALSE(playback.base.completed);
  models.evaluate({3, 0.22});
  const auto in_flight = portrait_origin(models, head, true);
  CHECK(in_flight != standing);
  CHECK(models.registry().get<skeletal::SkeletonPose>(root).sampled_at == Approx(0.22));
  models.evaluate({13, 1.02});
  const auto terminal = portrait_origin(models, head, true);
  CHECK(terminal != in_flight);
  CHECK(playback.base.completed);
  models.evaluate({24, 1.92});
  CHECK(portrait_origin(models, head, true) == terminal);
  CHECK(models.inspection_details()->stats.name_ == name);

  inspect(models, session, mouse);
  CHECK_FALSE(models.registry().valid(root));
  CHECK_FALSE(models.registry().valid(head));
  CHECK(models.inspection_occupant().monster == fl::monster::MonsterKind::FieldMouse);
  CHECK(models.registry().view<skeletal::SkeletonPose>().size() == 2);
}

TEST_CASE("Reusing even the full simulation handle cannot replace a retained actor",
          "[mobile][inspection][animation][events]") {
  using fl::monster::MonsterKind;
  entt::registry source;
  const auto first = source.create();
  const auto other = source.create();
  BattlefieldModels models;
  EquipmentAppearance gear;
  gear.mainhand = HandVisual::Blade;
  gear.offhand = HandVisual::Shield;
  models.assign({first, false, true, false, {}, gear}, {});
  models.assign({other, true, true, false, MonsterKind::FieldMouse, {}}, {});
  InspectionDetails original;
  original.stats.name_ = "Original";
  original.player = true;
  REQUIRE(models.inspect(first, original));
  const auto old_root = models.inspection_occupant().presentation;
  const auto sword = part(models, first, "sword");
  const auto shield = part(models, first, "shield");
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(sword));
  REQUIRE(models.registry().all_of<skeletal::BoneAttachment>(shield));

  // Releasing battlefield ownership before death must keep accepting events
  // from the same live source. Retirement then breaks that connection.
  models.remove(first);
  CHECK_FALSE(models.contains(first));
  CHECK(models.inspects_source(first));
  models.receive({{1, 0.08}, 0, CombatantDied{first}});
  models.receive({{1, 0.08}, 1, CombatantRetiring{first}});
  source.destroy(first, entt::to_version(first));
  const auto recycled = source.create();
  REQUIRE(recycled == first);
  models.assign({recycled, true, true, false, MonsterKind::GrassWolf, {}}, {2, 0.16});
  models.receive({{2, 0.16}, 2, CombatantRevived{recycled}});
  InspectionDetails replacement;
  replacement.stats.name_ = "Replacement";
  models.refresh_inspection(recycled, replacement, {});
  models.evaluate({2, 0.16});

  CHECK(models.inspection_details()->stats.name_ == "Original");
  CHECK(models.inspection_occupant().presentation == old_root);
  CHECK(models.inspection_occupant().appearance == gear);
  CHECK(models.registry().get<skeletal::BoneAttachment>(sword).owner == old_root);
  CHECK(models.registry().get<skeletal::BoneAttachment>(shield).owner == old_root);
  CHECK(models.presentation_root(recycled) != old_root);
  const auto& falling = models.registry().get<skeletal::AnimationPlayback>(old_root);
  CHECK(falling.role() == skeletal::Role::Death);
  CHECK_FALSE(falling.base.completed);

  // Replacing the selection during the death clip frees the old pose, rig
  // instance and both socket attachments. Clearing a live selection leaves
  // the battlefield's ownership in place.
  REQUIRE(models.inspect(other, replacement));
  CHECK_FALSE(models.registry().valid(old_root));
  CHECK_FALSE(models.registry().valid(sword));
  CHECK_FALSE(models.registry().valid(shield));
  CHECK(models.registry().view<skeletal::SkeletonPose>().size() == 2);
  const auto visible_root = models.inspection_occupant().presentation;
  models.clear_inspection();
  CHECK_FALSE(models.inspection_details());
  CHECK(models.registry().valid(visible_root));
  CHECK(models.contains(other));
}
