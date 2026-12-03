#include <concepts>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "fl/ecs/components/is_account.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/grand_central.hpp"
#include "fl/ecs/systems/change_combat_affinity.hpp"
#include "fl/presentation/session_context.hpp"
#include "fl/primitives/objective_system.hpp"

namespace {
using namespace fl::context;
using namespace fl::ecs::components;
using namespace fl::events;
using namespace fl::presentation;
using namespace fl::primitives;

template <class T> concept HasRandom = requires(const T& object) { object.rng(); };
template <class T> concept HasPartyCtx = requires(const T& object) { object.party_ctx(); };
template <class T> concept HasLoopCtx = requires(const T& object) { object.loop_ctx(); };
template <class T> concept HasEncounterCtx = requires(const T& object) { object.context(); };
template <class T> concept HasChildCtx = requires(const T& object) {
  object.entity_context(entt::null);
};
template <class Publisher, class Event>
concept CanPublish = requires(const Publisher& publisher, Event event) { publisher.publish(event); };
template <class T> concept CanCommitAffinity = requires(T& capability) {
  fl::ecs::systems::ChangeCombatAffinity::commit(capability, entt::null, CombatAffinity::Cloth);
};
template <class T> concept HasWorld = requires(const T& object) { object.reg(); };

static_assert(std::same_as<decltype(std::declval<AccountReadCtx>().reg()), const entt::registry&>);
static_assert(std::same_as<decltype(std::declval<AccountReadCtx>().account_data()), const AccountData&>);
static_assert(!HasRandom<AccountReadCtx> && !HasChildCtx<AccountReadCtx>);
static_assert(!std::convertible_to<AccountReadCtx, AccountCtx>);
static_assert(!HasPartyCtx<PartyData> && !HasLoopCtx<PartyData> && !HasEncounterCtx<EncounterData>);
static_assert(std::same_as<decltype(std::declval<const AccountData&>().log()), const CombatLog&>);
static_assert(std::same_as<decltype(std::declval<const PartyData&>().log()), const CombatLog&>);
static_assert(std::same_as<decltype(*std::declval<const PartyRoster&>().begin()), const MemberData&>);
static_assert(std::same_as<decltype(std::declval<const PartyMember&>().member_data()), const MemberData&>);
static_assert(std::same_as<decltype(std::declval<const IsParty&>().party_data()), const PartyData&>);
static_assert(std::same_as<decltype(std::declval<const IsAccount&>().account_data()), const AccountData&>);
static_assert(!std::copy_constructible<PartyRoster> && !std::copy_constructible<PartyMember>);
static_assert(!std::copy_constructible<IsAccount> && !std::copy_constructible<IsParty>);
static_assert(!std::copy_constructible<TrackXP>);
static_assert(!std::copy_constructible<PartyBus> && !std::copy_constructible<CombatantBus>);
static_assert(!std::copy_constructible<seerin::TimedScheduler<seerin::AtbOutEvent>>);
static_assert(std::same_as<decltype(SessionContext::story), const ObjectiveSystem*>);
static_assert(CanPublish<PartyIntents, EquipmentEquipRequested>);
static_assert(!CanPublish<PartyIntents, EquipmentEquipResolved> && !CanPublish<PartyIntents, PartyEvent>);
static_assert(!CanPublish<PartyIntents, CombatAffinityChanged>);
static_assert(CanPublish<StoryIntents, DialogueChoiceRequested>);
static_assert(!CanPublish<StoryIntents, StoryFact> && !CanPublish<StoryIntents, DialogueResolved>);
static_assert(!CanPublish<SessionIntents, SimulationRateApplied>);
static_assert(!CanPublish<SessionSelectionIntents, SessionChanged> && !HasWorld<PartyIntents>);
static_assert(CanCommitAffinity<PartyCtx> && !CanCommitAffinity<PartyIntents>);
} // namespace

TEST_CASE("Party intent and outcome capabilities use production listeners",
          "[events][architecture]") {
  fl::GrandCentral world{1, 1, 1, false, false, 17};
  world.innervate_event_system(false);
  auto account = world.account_context(0);
  auto& party = account.account_data().party(0);
  const auto hero = party.members().front().member_id();
  const PartyIntents intents{party.party_bus()};
  const PartyOutcomes outcomes{party.party_bus()};
  int replies = 0;
  {
    auto subscription = outcomes.subscribe<EquipmentEquipResolved>([&](const auto& result) {
      CHECK(result.member == hero);
      CHECK_FALSE(result.accepted);
      ++replies;
    });
    intents.publish(EquipmentEquipRequested{hero, fl::loot::EquipmentSlot::mainhand, entt::null});
    CHECK(replies == 1);
  }
  intents.publish(EquipmentEquipRequested{hero, fl::loot::EquipmentSlot::mainhand, entt::null});
  CHECK(replies == 1);
}

TEST_CASE("Wall-time partition and overdrive preserve production combat at equal beats",
          "[clock][events][architecture]") {
  fl::GrandCentral coarse{1, 1, 1, false, false, 42};
  fl::GrandCentral fine{1, 1, 1, false, false, 42};
  coarse.innervate_event_system(false);
  fine.innervate_event_system(false);
  const SessionIntents coarse_input{coarse.session_bus()};
  const SessionIntents fine_input{fine.session_bus()};
  fine_input.publish(SimulationRateRequested{4});
  coarse_input.publish(WallTimeElapsed{24.0});
  for (int i = 0; i < 600; ++i)
    fine_input.publish(WallTimeElapsed{0.01});
  for (int i = 0; i < 100; ++i)
    coarse_input.publish(WallTimeElapsed{0.0});
  CHECK(coarse.world_clock().elapsed_beats() ==
        24 * fl::primitives::WorldClock::kBeatsPerSecond);
  CHECK(coarse.world_clock().elapsed_beats() == fine.world_clock().elapsed_beats());

  const auto a = coarse.account_context(0);
  const auto b = fine.account_context(0);
  const auto& a_log = a.account_data().party(0).log().entries();
  const auto& b_log = b.account_data().party(0).log().entries();
  REQUIRE_FALSE(a_log.empty());
  REQUIRE(a_log.size() == b_log.size());
  for (std::size_t i = 0; i < a_log.size(); ++i)
    CHECK(a_log[i].text == b_log[i].text);
}
