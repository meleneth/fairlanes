#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "fl/generated/regression_content.hpp"
#include "fl/grand_central.hpp"
#include "fl/primitives/world_clock.hpp"
#include "fl/regression/session.hpp"
#include "fl/widgets/party_battle_screen.hpp"

namespace {

nlohmann::json completed_recording(int overdrive, bool render_view = false) {
  fl::regression::Options session_options{"woodland_mouse_duel", 42, 1200};
  fl::GrandCentral session_world{1, 1, fl::regression::party_size_for(session_options.fixture), false, false, session_options.seed, false, false, session_options.tower_balance};
  fl::regression::Session session{session_options, {session_world.account_context(0), session_world.world_clock(), [&session_world] { session_world.advance_beat(); }, [&session_world] { session_world.innervate_event_system(false); }}};
  session_world.world_clock().set_beat_rate_multiplier(overdrive);
  fl::widgets::PartyBattleScreen view{session_world.account_context(0), 0};
  while (!session.finished()) {
    session.advance_beat();
    if (session.beats() == 80) {
      session_world.world_clock().set_beat_rate_multiplier(8);
    }
    if (render_view && session.beats() % 12 == 0) {
      (void)view.Render();
    }
  }
  REQUIRE(session.outcome() == "hero_victory");
  return session.recording();
}

} // namespace

TEST_CASE("Seeded regression fights repeat their ordered events", "[regression][determinism]") {
  fl::regression::Options compact_options{"woodland_mouse_duel", 42, 1200};
  fl::GrandCentral compact_world{1, 1, fl::regression::party_size_for(compact_options.fixture), false, false, compact_options.seed, false, false, compact_options.tower_balance};
  fl::regression::Session compact{compact_options, {compact_world.account_context(0), compact_world.world_clock(), [&compact_world] { compact_world.advance_beat(); }, [&compact_world] { compact_world.innervate_event_system(false); }}};
  while (!compact.finished()) compact.advance_beat();
  REQUIRE(compact.summary().at("schema") == "fairlanes-regression-run-summary");
  REQUIRE(compact.summary().at("version") == 2);
  REQUIRE(compact.summary().at("seed") == 42);
  REQUIRE(compact.summary().at("outcome") == "hero_victory");
  REQUIRE(compact.recording().at("version") == 1);

  const auto first = compact.recording();
  const auto second = completed_recording(1);
  REQUIRE(first.at("events") == second.at("events"));
  REQUIRE(first.at("result") == second.at("result"));
  REQUIRE(first.at("regression_telemetry") == second.at("regression_telemetry"));
  REQUIRE(first.at("events").back().at("type") == "end");
  REQUIRE(first.at("events").back().at("outcome") == "hero_victory");
  const auto& telemetry = compact.summary().at("final_encounter").at("telemetry");
  REQUIRE(telemetry.at("schema") == "fairlanes-combat-telemetry");
  REQUIRE(telemetry.at("version") == 1);
  REQUIRE(telemetry.at("actions").at("attempted").get<int>() > 0);
  REQUIRE(telemetry.at("progress").at("hp_lost").get<int>() > 0);
  REQUIRE(telemetry.at("resources").at("available") == true);
  REQUIRE(telemetry.at("resources").at("resource_ids") ==
          nlohmann::json::array({"adrenaline", "reflexes"}));
  REQUIRE(telemetry.at("production").contains("materials_acquired"));
  REQUIRE(telemetry.at("production").at("materials_acquired") == 0);
  REQUIRE(telemetry.at("production").at("materials_consumed") == 0);
}

TEST_CASE("Overdrive changes pacing without changing gameplay events", "[regression][overdrive]") {
  REQUIRE(completed_recording(1).at("events") == completed_recording(8).at("events"));
}

TEST_CASE("Paired resource and consumable fixtures expose causal telemetry",
          "[regression][resources][consumables]") {
  auto run = [](std::string fixture, std::string variant, std::uint64_t seed,
                std::uint64_t cap) {
    fl::regression::Options session_options{std::move(fixture), seed, cap, 0, std::move(variant)};
  fl::GrandCentral session_world{1, 1, fl::regression::party_size_for(session_options.fixture), false, false, session_options.seed, false, false, session_options.tower_balance};
  fl::regression::Session session{session_options, {session_world.account_context(0), session_world.world_clock(), [&session_world] { session_world.advance_beat(); }, [&session_world] { session_world.innervate_event_system(false); }}};
    while (!session.finished()) session.advance_beat();
    return session.recording().at("result");
  };

  const auto empty = run("origin_resource_chain", "empty_adrenaline", 17, 5000);
  const auto full = run("origin_resource_chain", "full_adrenaline", 17, 5000);
  REQUIRE(empty.at("outgoing_damage").get<int>() < full.at("outgoing_damage").get<int>());
  REQUIRE(empty.at("telemetry").at("actors").at(0).at("resources").at("adrenaline").at(
              "generated") > 0);
  REQUIRE(empty.at("telemetry").at("actors").at(0).at("resources").at("adrenaline").at(
              "spent") > 0);
  REQUIRE(full.at("telemetry").at("actors").at(0).at("resources").at("adrenaline").at(
              "spent") > 0);

  const auto low = run("origin_reflex_scaling", "low_reflexes", 23, 2400);
  const auto high = run("origin_reflex_scaling", "high_reflexes", 23, 2400);
  REQUIRE(low.at("outgoing_damage").get<int>() < high.at("outgoing_damage").get<int>());
  REQUIRE(low.at("telemetry").at("actors").at(0).at("resource_bonus_total").get<int>() <
          high.at("telemetry").at("actors").at(0).at("resource_bonus_total").get<int>());

  const auto healing = run("origin_consumable_survival", "with_healing", 31, 3200);
  const auto flask = run("origin_consumable_survival", "with_attack_flask", 31, 3200);
  REQUIRE(healing.at("telemetry").at("actors").at(0).at("consumables_used") > 0);
  REQUIRE(healing.at("telemetry").at("actors").at(0).at("healing_received") > 0);
  REQUIRE(flask.at("telemetry").at("actors").at(0).at("flask_applications") == 1);
  REQUIRE(flask.at("telemetry").at("consumable_inventory").empty());
}

TEST_CASE("Rendering the combat view does not consume gameplay randomness",
          "[regression][presentation]") {
  REQUIRE(completed_recording(1).at("events") == completed_recording(1, true).at("events"));
}

TEST_CASE("Beat cap is recorded separately from a loss and divergence is located",
          "[regression][recording]") {
  fl::regression::Options capped_options{"woodland_mouse_duel", 42, 1};
  fl::GrandCentral capped_world{1, 1, fl::regression::party_size_for(capped_options.fixture), false, false, capped_options.seed, false, false, capped_options.tower_balance};
  fl::regression::Session capped{capped_options, {capped_world.account_context(0), capped_world.world_clock(), [&capped_world] { capped_world.advance_beat(); }, [&capped_world] { capped_world.innervate_event_system(false); }}};
  capped.advance_beat();
  REQUIRE(capped.finished());
  REQUIRE(capped.outcome() == "beat_cap");
  REQUIRE(capped.recording().at("result").at("outcome") == "beat_cap");

  auto strict_content = capped.recording();
  strict_content["content_sha256"] = "different";
  REQUIRE(capped.first_divergence(strict_content).value().find("content identity") !=
          std::string::npos);
  strict_content.erase("content_identity_policy");
  REQUIRE_FALSE(capped.first_divergence(strict_content).has_value());

  auto changed = capped.recording();
  changed["events"][0]["outcome"] = "mouse_victory";
  const auto divergence = capped.first_divergence(changed);
  REQUIRE(divergence.has_value());
  REQUIRE(divergence->find("event 0") != std::string::npos);
}

TEST_CASE("Ruby floor ten consolidates early physical combat for the opening party",
          "[regression][generated]") {
  const auto* scenario = fl::regression::generated_content::find("origin_woodland_floor10");
  REQUIRE(scenario != nullptr);
  REQUIRE(scenario->seeds.size() == 8);
  fl::regression::Options offense{"origin_woodland_floor10", 3, 2400, 0, "offensive"};
  auto defense = offense;
  defense.variant = "defensive";
  fl::regression::Options first_options{offense};
  fl::GrandCentral first_world{1, 1, fl::regression::party_size_for(first_options.fixture), false, false, first_options.seed, false, false, first_options.tower_balance};
  fl::regression::Session first{first_options, {first_world.account_context(0), first_world.world_clock(), [&first_world] { first_world.advance_beat(); }, [&first_world] { first_world.innervate_event_system(false); }}};
  fl::regression::Options second_options{defense};
  fl::GrandCentral second_world{1, 1, fl::regression::party_size_for(second_options.fixture), false, false, second_options.seed, false, false, second_options.tower_balance};
  fl::regression::Session second{second_options, {second_world.account_context(0), second_world.world_clock(), [&second_world] { second_world.advance_beat(); }, [&second_world] { second_world.innervate_event_system(false); }}};
  const auto& base = first.recording().at("initial_state");
  const auto& defensive = second.recording().at("initial_state");
  REQUIRE(base.size() == 5);
  REQUIRE(base.at(2).at("name") == "Antler Stag");
  REQUIRE(base.at(3).at("name") == "Bark Smack");
  REQUIRE(base.at(4).at("name") == "Bumpkin Hare");
  REQUIRE(base.at(0).at("stats").at("armor") == 1);
  REQUIRE(base.at(0).at("gear") == nlohmann::json::array({"village_guard_hide"}));
  REQUIRE(base.at(0).at("loadout") == nlohmann::json::array({"thump/1"}));
  REQUIRE(defensive.at(0).at("loadout") == nlohmann::json::array({"brace/1"}));
  while (!first.finished()) first.advance_beat();
  while (!second.finished()) second.advance_beat();
  REQUIRE(first.outcome() == "hero_victory");
  REQUIRE(second.outcome() == "enemy_victory");
  REQUIRE(first.recording().at("result").at("beats") < second.recording().at("result").at("beats"));
  REQUIRE(second.recording().at("result").at("brace_consumptions") > 0);
  fl::regression::Options repeated_options{defense};
  fl::GrandCentral repeated_world{1, 1, fl::regression::party_size_for(repeated_options.fixture), false, false, repeated_options.seed, false, false, repeated_options.tower_balance};
  fl::regression::Session repeated{repeated_options, {repeated_world.account_context(0), repeated_world.world_clock(), [&repeated_world] { repeated_world.advance_beat(); }, [&repeated_world] { repeated_world.innervate_event_system(false); }}};
  while (!repeated.finished()) repeated.advance_beat();
  REQUIRE(repeated.recording().at("events") == second.recording().at("events"));
}

TEST_CASE("Brace learning persists into the next authored encounter and is selected normally",
          "[regression][generated][brace][learning][progression]") {
  fl::regression::Options learned{"origin_woodland_brace_progression", 1, 3200, 0, "learn_brace"};
  auto control = learned;
  control.variant = "no_brace";
  fl::regression::Options progression_options{learned};
  fl::GrandCentral progression_world{1, 1, fl::regression::party_size_for(progression_options.fixture), false, false, progression_options.seed, false, false, progression_options.tower_balance};
  fl::regression::Session progression{progression_options, {progression_world.account_context(0), progression_world.world_clock(), [&progression_world] { progression_world.advance_beat(); }, [&progression_world] { progression_world.innervate_event_system(false); }}};
  fl::regression::Options without_brace_options{control};
  fl::GrandCentral without_brace_world{1, 1, fl::regression::party_size_for(without_brace_options.fixture), false, false, without_brace_options.seed, false, false, without_brace_options.tower_balance};
  fl::regression::Session without_brace{without_brace_options, {without_brace_world.account_context(0), without_brace_world.world_clock(), [&without_brace_world] { without_brace_world.advance_beat(); }, [&without_brace_world] { without_brace_world.innervate_event_system(false); }}};
  while (!progression.finished()) progression.advance_beat();
  while (!without_brace.finished()) without_brace.advance_beat();

  const auto& recording = progression.recording();
  REQUIRE(recording.at("version") == 2);
  REQUIRE(recording.at("encounters").size() == 2);
  REQUIRE(recording.at("encounter_results").size() == 2);
  REQUIRE(recording.at("encounter_results").at(0).at("telemetry").at("duration_uwu") > 0);
  REQUIRE(recording.at("encounter_results").at(1).at("telemetry").at("duration_uwu") > 0);
  REQUIRE(recording.at("encounter_results").at(0).at("outcome") == "hero_victory");
  REQUIRE(recording.at("encounter_results").at(1).at("outcome") == "hero_victory");
  REQUIRE(std::ranges::any_of(recording.at("events"), [](const auto& event) {
    return event.value("type", "") == "skill_witnessed" && event.value("skill", "") == "brace/1";
  }));
  REQUIRE(recording.at("external_inputs").at(0).at("skill") == "brace/1");
  REQUIRE(
      std::ranges::find(recording.at("final_party_state").at(0).at("known_skills"), "brace/1") !=
      recording.at("final_party_state").at(0).at("known_skills").end());
  REQUIRE(recording.at("final_party_state").at(0).at("loadout") ==
          nlohmann::json::array({"brace/1"}));
  REQUIRE(recording.at("encounter_results").at(1).at("brace_applications") > 0);
  REQUIRE(recording.at("encounter_results").at(1).at("brace_consumptions") > 0);
  REQUIRE(recording.at("encounter_results").at(1).at("brace_mitigated_damage") > 0);
  REQUIRE(without_brace.recording().at("encounter_results").at(1).at("brace_applications") == 0);
  REQUIRE(without_brace.recording().at("encounter_results").at(1).at("brace_mitigated_damage") ==
          0);
  REQUIRE(without_brace.recording().at("external_inputs").at(0).at("skill") == "thump/1");
  REQUIRE(recording.at("result").at("beats") > without_brace.recording().at("result").at("beats"));
  REQUIRE(progression.summary().at("encounters").size() == 2);
  REQUIRE(progression.summary().at("encounters").at(1).at("brace_mitigated_hits") > 0);
  REQUIRE(progression.summary().at("encounters").at(1).at("brace_mitigated_damage") > 0);
  REQUIRE(progression.summary().at("party_state_before_encounters").size() == 2);

  fl::regression::Options repeated_options{learned};
  fl::GrandCentral repeated_world{1, 1, fl::regression::party_size_for(repeated_options.fixture), false, false, repeated_options.seed, false, false, repeated_options.tower_balance};
  fl::regression::Session repeated{repeated_options, {repeated_world.account_context(0), repeated_world.world_clock(), [&repeated_world] { repeated_world.advance_beat(); }, [&repeated_world] { repeated_world.innervate_event_system(false); }}};
  while (!repeated.finished()) repeated.advance_beat();
  REQUIRE(repeated.recording().at("events") == recording.at("events"));
  REQUIRE(repeated.recording().at("encounter_results") == recording.at("encounter_results"));
}

TEST_CASE("Floor fifty records Honey Badger Dire Bleed without changing its danger",
          "[regression][generated][dire-bleed]") {
  fl::regression::Options baseline_options{"origin_woodland_honey_badger", 1, 4000, 0, "offensive"};
  fl::GrandCentral baseline_world{1, 1, fl::regression::party_size_for(baseline_options.fixture), false, false, baseline_options.seed, false, false, baseline_options.tower_balance};
  fl::regression::Session baseline{baseline_options, {baseline_world.account_context(0), baseline_world.world_clock(), [&baseline_world] { baseline_world.advance_beat(); }, [&baseline_world] { baseline_world.innervate_event_system(false); }}};
  while (!baseline.finished()) baseline.advance_beat();
  const auto& initial = baseline.recording().at("initial_state");
  const auto& result = baseline.recording().at("result");
  REQUIRE(initial.size() == 3);
  REQUIRE(initial.at(2).at("name") == "Honey Badger");
  REQUIRE(result.at("eviscerate_casts") >= 5);
  REQUIRE(result.at("bleed_applications") >= 4);
  REQUIRE(result.at("bleed_ticks") == 20);
  REQUIRE(result.at("bleed_tick_damage") == 40);
  REQUIRE(result.at("bleed_deaths") == 2);
  REQUIRE(result.at("bleed_clears") >= 4);
  REQUIRE(result.at("bleed_active_at_end") == 0);
  REQUIRE(result.at("longest_bleed_seconds") > 11.0);
  REQUIRE(result.at("survivors") == 0);
  REQUIRE(baseline.outcome() == "enemy_victory");
}

TEST_CASE("Stag lesson requires equipped Observe and retains learned Brace",
          "[regression][generated][brace][learning]") {
  fl::regression::Options observed{"origin_woodland_stag_lesson", 1, 1200, 0, "observe_equipped"};
  auto control = observed;
  control.variant = "observe_unequipped";
  fl::regression::Options lesson_options{observed};
  fl::GrandCentral lesson_world{1, 1, fl::regression::party_size_for(lesson_options.fixture), false, false, lesson_options.seed, false, false, lesson_options.tower_balance};
  fl::regression::Session lesson{lesson_options, {lesson_world.account_context(0), lesson_world.world_clock(), [&lesson_world] { lesson_world.advance_beat(); }, [&lesson_world] { lesson_world.innervate_event_system(false); }}};
  fl::regression::Options without_observe_options{control};
  fl::GrandCentral without_observe_world{1, 1, fl::regression::party_size_for(without_observe_options.fixture), false, false, without_observe_options.seed, false, false, without_observe_options.tower_balance};
  fl::regression::Session without_observe{without_observe_options, {without_observe_world.account_context(0), without_observe_world.world_clock(), [&without_observe_world] { without_observe_world.advance_beat(); }, [&without_observe_world] { without_observe_world.innervate_event_system(false); }}};
  while (!lesson.finished()) lesson.advance_beat();
  while (!without_observe.finished()) without_observe.advance_beat();

  const auto stag_braces = [](const nlohmann::json& recording) {
    return std::ranges::count_if(recording.at("events"), [](const auto& event) {
      return event.value("type", "") == "action" && event.value("actor", "") == "enemy1" &&
             event.value("skill", "") == "brace/1";
    });
  };
  REQUIRE(stag_braces(lesson.recording()) == 1);
  REQUIRE(stag_braces(without_observe.recording()) == 1);

  const auto& learned_party = lesson_world.accounts().front().parties().front();
  const auto& control_party = without_observe_world.accounts().front().parties().front();
  REQUIRE(learned_party.members().front().grimoire().knows(fl::skills::SkillId::Brace));
  REQUIRE_FALSE(control_party.members().front().grimoire().knows(fl::skills::SkillId::Brace));
  REQUIRE(std::ranges::any_of(lesson.recording().at("events"), [](const auto& event) {
    return event.value("type", "") == "action" && event.value("actor", "") == "hero1" &&
           event.value("skill", "") == "brace/1";
  }));
}

TEST_CASE("Brace practice records application, spending, and ordinary follow-up",
          "[regression][generated][brace]") {
  fl::regression::Options braced{"origin_woodland_brace_practice", 1, 1600, 0, "braced"};
  auto unbraced_options = braced;
  unbraced_options.variant = "unbraced";
  fl::regression::Options with_brace_options{braced};
  fl::GrandCentral with_brace_world{1, 1, fl::regression::party_size_for(with_brace_options.fixture), false, false, with_brace_options.seed, false, false, with_brace_options.tower_balance};
  fl::regression::Session with_brace{with_brace_options, {with_brace_world.account_context(0), with_brace_world.world_clock(), [&with_brace_world] { with_brace_world.advance_beat(); }, [&with_brace_world] { with_brace_world.innervate_event_system(false); }}};
  fl::regression::Options without_brace_options{unbraced_options};
  fl::GrandCentral without_brace_world{1, 1, fl::regression::party_size_for(without_brace_options.fixture), false, false, without_brace_options.seed, false, false, without_brace_options.tower_balance};
  fl::regression::Session without_brace{without_brace_options, {without_brace_world.account_context(0), without_brace_world.world_clock(), [&without_brace_world] { without_brace_world.advance_beat(); }, [&without_brace_world] { without_brace_world.innervate_event_system(false); }}};
  while (!with_brace.finished()) with_brace.advance_beat();
  while (!without_brace.finished()) without_brace.advance_beat();

  const auto& events = with_brace.recording().at("events");
  REQUIRE(std::ranges::any_of(events, [](const auto& event) {
    return event.value("type", "") == "action" && event.value("actor", "") == "hero1" &&
           event.value("skill", "") == "brace/1";
  }));
  REQUIRE(std::ranges::any_of(events, [](const auto& event) {
    return event.value("type", "") == "state" && event.value("actor", "") == "hero1" &&
           event.at("after").at("statuses") == nlohmann::json::array({"Brace"});
  }));

  std::vector<int> braced_hits;
  std::vector<int> ordinary_hits;
  for (const auto& event : events)
    if (event.value("type", "") == "hit" && event.value("target", "") == "hero1")
      braced_hits.push_back(event.at("damage"));
  for (const auto& event : without_brace.recording().at("events"))
    if (event.value("type", "") == "hit" && event.value("target", "") == "hero1")
      ordinary_hits.push_back(event.at("damage"));
  REQUIRE(braced_hits.size() >= 2);
  REQUIRE_FALSE(ordinary_hits.empty());
  REQUIRE(braced_hits[0] < ordinary_hits[0]);
  REQUIRE(braced_hits[1] > braced_hits[0]);
}

TEST_CASE("Plains Cover recording preserves aim and resolves both hit targets",
          "[regression][generated][cover]") {
  fl::regression::Options session_options{"origin_plains_cover_lesson", 1, 1600, 0, "cover"};
  fl::GrandCentral session_world{1, 1, fl::regression::party_size_for(session_options.fixture), false, false, session_options.seed, false, false, session_options.tower_balance};
  fl::regression::Session session{session_options, {session_world.account_context(0), session_world.world_clock(), [&session_world] { session_world.advance_beat(); }, [&session_world] { session_world.innervate_event_system(false); }}};
  while (!session.finished()) session.advance_beat();
  const auto& events = session.recording().at("events");
  const auto charge = std::ranges::find_if(events, [](const auto& event) {
    return event.value("type", "") == "action" && event.value("actor", "") == "enemy2" &&
           event.value("skill", "") == "bumper_rush/1";
  });
  REQUIRE(charge != events.end());
  const auto charge_seq = charge->at("seq").get<std::size_t>();
  const auto before = [charge_seq](const auto& event) {
    return event.value("type", "") == "hit" && event.value("skill", "") == "pebble_spit/1" &&
           event.value("actor", "").starts_with("hero") && event.value("target", "") == "enemy2" &&
           event.at("seq").template get<std::size_t>() < charge_seq;
  };
  const auto after = [charge_seq](const auto& event) {
    return event.value("type", "") == "hit" && event.value("skill", "") == "pebble_spit/1" &&
           event.value("actor", "").starts_with("hero") && event.value("target", "") == "enemy1" &&
           event.at("seq").template get<std::size_t>() > charge_seq;
  };
  REQUIRE(std::ranges::any_of(events, before));
  REQUIRE(std::ranges::any_of(events, after));
  REQUIRE(std::ranges::any_of(events, [](const auto& event) {
    return event.value("type", "") == "action" && event.value("actor", "").starts_with("hero") &&
           event.value("target", "") == "enemy1" && event.value("skill", "") == "pebble_spit/1";
  }));
}
