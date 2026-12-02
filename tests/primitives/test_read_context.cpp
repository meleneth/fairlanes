#include <concepts>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "fl/ecs/components/is_account.hpp"
#include "fl/ecs/components/is_party.hpp"
#include "fl/ecs/components/party_member.hpp"
#include "fl/ecs/components/track_xp.hpp"
#include "fl/grand_central.hpp"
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
static_assert(std::same_as<decltype(SessionContext::story), const ObjectiveSystem*>);
static_assert(CanPublish<PartyIntents, EquipmentEquipRequested>);
static_assert(!CanPublish<PartyIntents, EquipmentEquipResolved> && !CanPublish<PartyIntents, PartyEvent>);
static_assert(CanPublish<StoryIntents, DialogueChoiceRequested>);
static_assert(!CanPublish<StoryIntents, StoryFact> && !CanPublish<StoryIntents, DialogueResolved>);
static_assert(!CanPublish<SessionSelectionIntents, SessionChanged> && !HasWorld<PartyIntents>);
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
