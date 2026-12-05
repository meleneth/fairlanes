#pragma once

#include <functional>

#include "fl/context.hpp"
#include "fl/events/event_capability.hpp"
#include "fl/events/session_bus.hpp"
#include "fl/events/raid_bus.hpp"
#include "fl/presentation/combat_visual_events.hpp"
#include "fl/events/story_bus.hpp"
#include "fl/primitives/world_clock.hpp"

namespace fl::primitives { class ObjectiveSystem; }
namespace fl::presentation {

using PartyIntents = fl::events::EventPublisher<fl::events::PartyBus,
    fl::events::SkillEquipRequested, fl::events::SkillDropRequested, fl::events::EquipmentEquipRequested,
    fl::events::CombatAffinityRequested, fl::events::TowerSelectionRequested,
    fl::events::FarmingPlanRequested, fl::events::ForgottenSkillFarmRequested,
    fl::events::PartyActivityRequested, fl::events::StoredItemRequested,
    fl::events::PartyReturnToTownRequested>;
using PartyOutcomes = fl::events::EventObserver<fl::events::PartyBus,
    fl::events::SkillEquipResolved, fl::events::SkillDropResolved, fl::events::EquipmentEquipResolved,
    fl::events::CombatAffinityResolved, fl::events::TowerSelectionResolved,
    fl::events::ForgottenSkillFarmResolved, fl::events::MemberJoined,
    fl::events::RosterTransferCommitted,
    fl::events::PartyCombatStarted, fl::events::PartyVictory, fl::events::PartyLeftCombat,
    fl::events::EquipmentEquipped>;
struct PartyInteraction {
  PartyIntents intents;
  PartyOutcomes outcomes;
};

using PartyInteractions = std::function<PartyInteraction(std::size_t)>;

using StoryIntents = fl::events::EventPublisher<fl::events::StoryBus,
    fl::events::DialogueOpenRequested, fl::events::DialogueChoiceRequested,
    fl::events::VillagePurchaseRequested, fl::events::RecruitmentClaimRequested,
    fl::events::AutoplayRequested>;
using StoryOutcomes = fl::events::EventObserver<fl::events::StoryBus, fl::events::DialogueResolved>;

using RateIntents = fl::events::EventPublisher<fl::events::SessionBus,
    fl::events::SimulationRateRequested>;
using RateOutcomes = fl::events::EventObserver<fl::events::SessionBus,
    fl::events::SimulationRateApplied>;

using RaidOutcomes = fl::events::EventObserver<fl::events::RaidBus, fl::events::RaidStarted>;

using SessionIntents = fl::events::EventPublisher<fl::events::SessionBus,
    fl::events::WallTimeElapsed, fl::events::SimulationSuspended,
    fl::events::SimulationResumed, fl::events::SimulationRateRequested,
    fl::events::RenderPreparationRequested, fl::events::SimulationAutoplayToggleRequested,
    fl::events::SimulationViewPaused>;

struct SessionContext {
  fl::context::AccountReadCtx account;
  SessionIntents events;
  const fl::primitives::WorldClock& clock;
  const fl::primitives::ObjectiveSystem* story;
  StoryIntents story_intents;
  StoryOutcomes story_outcomes;
  PartyInteractions party_events;
  std::function<bool()> autoplay;
  CombatVisualOutcomes combat_visuals;
  RaidOutcomes raid_outcomes;
  PresentationClock presentation_now;
};

struct ChaosRequested {};
struct JourneyRequested {};
struct SessionChanged { SessionContext context; bool chaos; };
using SessionSelectionEvent = std::variant<ChaosRequested, JourneyRequested, SessionChanged>;
using SessionSelectionBus = seerin::VariantBus<SessionSelectionEvent>;
using SessionSelectionIntents =
    fl::events::EventPublisher<SessionSelectionBus, ChaosRequested, JourneyRequested>;
using SessionSelectionOutcomes = fl::events::EventObserver<SessionSelectionBus, SessionChanged>;

} // namespace fl::presentation
