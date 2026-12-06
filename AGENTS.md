# Local Clean Code Conventions

- Keep UI components focused on rendering, event routing, and view state. Command parsing and command behavior should live in a dedicated class, with widgets wiring UI effects through small callbacks.
- Prefer data-oriented model classes for account, party, inventory, and encounter state. Views should read from those models rather than duplicating state.
- When adding a new screen, keep navigation decisions at the root/shell layer and keep each screen responsible for one presentation concern.
- Reuse existing widgets for repeated presentation, especially combatants, party status, logs, and inventory-style rows.
- Add narrow seams only where they remove real coupling. Avoid burying application behavior inside FTXUI render methods.

# Local Build

- Implementation work is complete only after required tests pass and all task
  changes are committed. Verify Git status before reporting completion; do not
  leave validated work uncommitted.

- Use the existing `build-linux-debug` tree through the quiet wrapper for normal
  checks: `scripts/build` to compile, `scripts/build fairlanes_tests` for a
  target, and `scripts/build --test` to compile and run CTest. It keeps complete
  output in `build-linux-debug/logs` while showing only concise results. Use
  `--verbose` only when live underlying output is genuinely useful.
- Fairlanes compiles are slow. When monitoring an ongoing build, wait up to five
  minutes between checks; completion will return earlier. Do not poll every few
  seconds and waste agent context on unchanged build state.

# Local Debugging

- In this dev-container + FTXUI setup, GDB output is usually swallowed by the alternate screen buffer and is not a reliable workflow. Do not spend time on GDB-first debugging here.
- Prefer reproducible checks instead: targeted test runs, temporary log breadcrumbs, assertions, and sanitizer builds.

# Fairlanes Agent Notes

These notes summarize the repo Markdown as of 2026-05-11. Keep them current when
the docs change.

## Project Shape

Fairlanes is a C++20 CMake project for an autobattler / Progress Quest-like game
experiment. The current architecture is intentionally built around:

- EnTT ECS for what exists: entities and components.
- SML / Seerin / PartyLoop state machines for how things progress.
- eventpp-backed project bus types for how systems communicate.
- FTXUI widgets for the terminal UI surface.

The design priority is clarity of structure first, then gameplay complexity on
top.

## Canonical game design

Before implementing gameplay, read the relevant documents under
[`design/`](design/README.md). That directory is authoritative for accepted
design intent. Treat `brainstorms/` as exploratory and generated documents as
implementation/declaration reports, not design authority.

Keep intended behavior distinct from implemented behavior. Report
contradictions instead of silently resolving them, and never promote a
speculative idea into a canonical rule without explicit approval. In
particular, do not introduce character classes, innate role specializations, or
biome-derived hero abilities; see
[`design/characters.md`](design/characters.md). Preserve the event-operated
progression architecture described in
[`design/parties-and-recruitment.md`](design/parties-and-recruitment.md).

Use `scripts/build` and `scripts/regress` for token-efficient validation. A
canonical design change and its gameplay implementation should be reviewed as
separate changes when appropriate.

## Build And Test

Typical local build and test:

```sh
scripts/build
scripts/build --test
```



Formatting target mentioned by README:

```sh
cmake --build . --target clang-format
```

Automated agents should use `scripts/build`, `scripts/build --test`, and
`scripts/regress` instead of raw CMake, Ninja, CTest, or full recording output.
On failure, inspect the concise diagnostic first and open the log path it reports
only when more context is necessary. See `docs/quiet-build.md`.

Tracy profiling is integrated. Windows may show a network access warning when the
game runs because Tracy opens a connection for live profiling.

## Architectural Rules

Read behavior in this order:

1. Data: ECS entities and components.
2. Flow: FSM / Seerin / PartyLoop.
3. Signals: event buses, dispatchers, and listeners.

GrandCentral is exclusively the world composition root. Only its own implementation
and executable bootstrap translation units may name it. Consumers must receive
narrow contexts or explicit capabilities, never the root itself (including forward
declarations, members, arguments, and return values). Tests may construct their
fixture worlds at the test composition boundary. The mandatory
`fairlanes_architecture_check` target enforces the production source boundary.

Context objects are central, intentionally subtle API objects. They are not just
bundles of convenience references. They encode what a piece of code is allowed
to see, which log it writes to, and how far through the world graph it can move.

Use the narrowest context that fits:

- EntityCtx for entity-local work.
- BuildCtx for setup/construction.
- PartyCtx for party-scoped gameplay and party bus access.
- AccountCtx for account-level navigation and scoped context creation.
- AttackCtx for transient attacker/defender/damage state.
- WorldCoreCtx-style code when only registry, RNG, and log are needed.

Contexts are pointer-backed but expose reference-returning accessors. Treat the
raw pointer storage as an implementation detail and the context type as the
authority boundary.

Contexts frequently morph into narrower or adjacent context types to match API
needs:

- `AccountCtx::party_context(...)` creates party-scoped authority from an
  account.
- `AccountCtx::entity_context(...)` creates entity-scoped authority using the
  account log.
- `PartyCtx::entity_context(...)` creates entity-scoped authority using the party
  log.
- `PartyCtx::build_context()` narrows setup code to registry, RNG, and party log.
- `AttackCtx::make_attack(...)` creates transient combat authority from a
  `PartyCtx`.
- `EntityCtx::expect_party_ctx()` rehydrates a party context from an entity that
  really has `IsParty`.

The log attached to a context matters. There are several real `CombatLog`
instances: the master GrandCentral log, one per account, and one per party.
`ctx.log()` is therefore not a generic global logger. It is the current scope's
human-facing trace surface. When changing context conversions, preserve which log
the new context should write to.

## Ownership And Handle Stability

The object graph deliberately uses owning containers and pointer-stable storage
so contexts can stay lightweight without becoming dangling traps.

Current ownership shape:

- `GrandCentral` owns `std::deque<AccountData> accounts_`.
- `AccountData` owns stable `std::deque<MemberData> characters_`,
  `std::deque<PartyData> parties_`, an account `CombatLog`, and account-scoped
  discovery.
- `PartyData` owns a non-owning `PartyRoster` assignment view, a party
  `CombatLog`, a `PartyCtx`, a `PartyLoopMachine`, optional `EncounterData`, and
  a party bus.
- `PartyData::party_ctx_` points back into the account/party/world objects it was
  built from.
- `GrandCentral` owns the master `CombatLog` through `std::unique_ptr` and wires a
  `FancyLogSink` to the `LogBus`.

The use of `std::deque` is important. Code stores references and pointers into
the account, party, and account-owned character collections through contexts,
components, roster views, and UI objects. Do not casually replace these deques
with vectors: vector reallocation would invalidate handles that the current API
relies on being stable.

The `std::unique_ptr<CombatLog>` members are also part of the stability story:
moving an `AccountData` or `PartyData` should not move the actual log object that
existing contexts point at.

When documenting or changing object APIs, spell out:

- who owns the object
- whether references/pointers/contexts to it are expected to remain stable
- which context type may expose it
- which log scope it uses
- whether moving the owner preserves the pointee's address

Do not store long-lived raw pointers to temporary contexts. Store or derive a
context from stable owner data, or make lifetime explicit with RAII.

## ECS Guidance

`Stats` holds name, current/max HP, flat Attack, flat Armor, and per-channel
percentage resistances. Thump alone opts into Attack. `TakeDamage` applies
Stats and equipped-gear resistances before percentage status modifiers, then
Armor for direct physical hits before the positive-hit minimum. Periodic and
scripted damage bypass Attack and Armor, but use resistances. Level and XP live
in `TrackXP`. The component builder loads legacy resistance JSON; MP fields are
ignored. No save loader exists yet.

Components should be small, explicit, focused data. Do not turn components into
policy-heavy objects or "bags of whatever."

Systems describe what happens to component data. If logic reads components,
modifies components, or reacts to gameplay events, it probably belongs in an ECS
system rather than inside a component.

Good entry points:

- `src/fl/ecs/components/stats.hpp`
- `src/fl/ecs/components/color_override.hpp`
- `src/fl/ecs/systems/take_damage.cpp`
- `src/fl/ecs/systems/grant_xp_to_party.cpp`

Watch for implicit ordering between systems. If correctness depends on ordering,
make it explicit in code and docs.

## Event Guidance

Fairlanes uses eventpp mostly through project-level bus types, not raw eventpp
usage everywhere. Search by domain terms first:

- `PartyBus`
- `AccountBus`
- `PartyEvent`
- `AccountEvent`
- `appendListener`
- `dispatch(`

Mental model:

```text
event enum -> dispatch() -> appendListener()
```

Events should be clearly named, specific, narrow, and meaningful. Avoid vague
events such as "updated", "changed", or "thing_happened" unless the domain really
supports that meaning.

Use events when one action should be observable by multiple consumers or when the
producer should not know every downstream reaction. Do not use events just to
avoid making a direct dependency decision.

Subscription lambdas are central to the event model. If a lambda captures
`this`, the subscribing object must own the listener handle and remove it before
the captured object can die. `FancyLogSink` and beat forwarding in `PartyData`
are examples worth studying before adding more subscriptions.

## FSM And Combat Flow

FSMs are first-class structure in this repo. Do not put inline lambdas inside
SML or other state-machine transition table definitions. Use named guard/action
callables and named Ops functions so the table reads as states, events, guards,
and actions instead of embedded policy.

When reading or changing FSM-heavy code, identify:

1. Current state.
2. Triggering event.
3. Guards.
4. Transition target.
5. Transition actions.
6. Events emitted by the transition.

`PartyLoop` is a main state machine. `NextEvent` acts like its general advance
event. The `Farming` state is especially important because it may redirect to
town work, process combat in place, or fall through depending on guards.

Seerin owns the ATB combat timing model: time progression, readiness, action
scheduling, and who acts next. If a change touches combat timing or turn
readiness, it probably belongs in or near Seerin.

Important Seerin invariant from the docs: only one combatant is active at a time.
When that combatant signals `seerin::FinishedTurn{entity_id}`, the next ready
combatant, if any, becomes active.

`entt::entity{}` is the null sentinel (`entt::null`), not a real entity.

## Combat Loop And Timed Intent

The combat loop is fed by several state/event layers. Keep the chain visible
when changing it:

1. `GrandCentral` emits global `seerin::Beat` events.
2. `PartyData::hook_to_beat(...)` forwards each global beat to the party beat bus
   and calls `PartyLoopMachine::beat_event()`.
3. `PartyLoopMachine` processes `NextEvent` through the SML `PartyLoop`.
4. `PartyLoop::Farming` may create a `thump_it_out()` encounter on entry.
5. While in combat, `PartyLoop::combat_tick(...)` dispatches
   `PartyEvent::Tick`.
6. `EncounterData` listens for party ticks and emits ATB `Beat` events.
7. `AtbEngine::on_beat(...)` advances the timed scheduler, ticks each
   combatant's `AtbMachine`, and pumps ready combatants into active turns.
8. `EncounterData` listens for `BecameActive` and schedules the action sequence.

This layered flow is intentional: party lifecycle, encounter lifecycle, ATB
readiness, and visual/action timing are separate concerns that meet through
events and contexts.

`TimedScheduler` uses `uWu` time. One beat is `UWU_PER_BEAT == 80`; the default
ATB full charge is `4800`, which is 60 beats. `on_beat()` advances scheduler time
by one beat and runs due work.

There are two scheduler styles:

- Preferred long-term shape: `schedule_at`, `schedule_in`, and
  `schedule_in_beats` emit typed events.
- Current practical shape: `schedule_smelly_at`, `schedule_smelly_in`, and
  `schedule_smelly_in_beats` store callbacks with grep-able notes.

The "smelly" callback API is a deliberate transitional tool, not random mess. It
currently captures intent over time better than scattered immediate side effects,
especially for animation-like sequencing.

Best current example: `EncounterData::schedule_thump_sequence(...)`.

- attacker red pulse #1 fades from beat 10 to 20
- attacker red pulse #2 fades from beat 30 to 40
- defender yellow hit fades from beat 50 to 70
- damage applies at beat 60
- the turn finishes at beat 71

Dire Bleed is the current best bespoke example for eventful status effects and
self-cleaning subscriptions. Study `EncounterData::schedule_eviscerate_sequence`,
`EncounterData::schedule_dire_bleed_tick`, `EncounterData::bind_dire_bleed_cleanup`,
and `EncounterData::clear_dire_bleed` in `src/fl/primitives/encounter_data.cpp`,
plus `src/fl/ecs/components/dire_bleed.hpp`, before adding another lingering
combat status. It shows the pattern of scheduling repeated beat work, applying
an ECS status and HP-bar visual override, listening for both player death and
left-combat events, and letting either event remove both subscriptions and
clear the status/visual marker.

The fade helper, `schedule_reek_fade(...)`, schedules a sequence of
`ColorOverride` updates using native RGB interpolation, then schedules a
clear on `end_beat + 1`. This is the best current pattern for "show the intent
over time, then clean up the visual marker."

When adding timed behavior:

- prefer one named scheduling function that describes the whole sequence
- give every smelly callback a useful note string
- capture only stable handles: usually entity ids and pointers/references whose
  owner outlives the scheduled work
- schedule cleanup explicitly
- keep the real gameplay effect at a clear beat in the sequence
- add tests for ordering, cleanup, and turn completion when possible

Test note: the timed scheduler tests in `tests/seerin/test_time_scheduler.cpp`
currently document useful expectations but are commented out. Re-enabling or
replacing them with compiling coverage should be a priority before this timing
layer grows much further.

## UI Guidance

Widgets project state; they are not gameplay authorities.

- `Combatant` shows one participant in combat and is a useful ECS-to-UI slice.
- `AccountBattleView` is the main account-level battle surface: combatants plus
  combat log.
- `FancyLog` renders game output with lightweight `[tag](text)` markup.

`FancyLog::append_markup(std::string_view utf8_line)` parses `[tag](text)`.
Unknown tags must degrade gracefully by rendering plain text rather than losing
content.

If gameplay changes what combatants are or what combat does, expect related UI
updates.

FTXUI deserves explicit care. This repo's UI is not just a debug afterthought:

- `RootComponent` owns screen switching and the console overlay.
- `AccountBattleView` renders party combat rows and account/party log panes.
- Its roster rows grow from three to four lines and show ATB when the full
  two-row-per-party roster uses less than two-thirds of the height below moon
  chrome. Keep enemy, player, and recovery row heights aligned.
- `LogWall` renders the master log plus account and party logs together.
- `ConsoleOverlay` writes commands into the currently selected `FancyLog`.
- `Combatant` is a compact projection of ECS state.

The Lospec500 palette is available through `fl::lospec500`:

- `raw_colors()` and `color_at(i)` expose `ftxui::Color`.
- `colors()` and `at(i)` expose decorators.
- `on_not_black(color)` applies foreground color over palette index 0.

Keep palette usage intentional. The current style map in `FancyLog` uses tagged
semantic colors such as `player_name`, `enemy_name`, `xp`, `level`, `error`,
`warn`, and `ability`. The next useful abstraction is likely a "pen" or color
grouping layer so code can ask for semantic roles instead of scattering numeric
palette indices.

## C++ Practices From The Docs

Prefer RAII when cleanup must happen reliably at scope exit. This applies beyond
memory: locks, files, sockets, temporary registrations, event subscriptions,
transactions, and scoped state changes.

Be careful with lambdas in event and FSM code. The capture list is part of the
design. Avoid capturing `this` or references when a callable may be stored,
deferred, or subscribed beyond the captured object's lifetime.

If a lambda starts carrying major policy, promote it into a named function,
object, or system that can be tested directly.

Lambdas are not incidental in this codebase. They show up in event subscriptions,
FTXUI render/event handlers, state machine actions, and local ECS/UI transforms.
Small lambdas are fine, but keep capture lists explicit and review lifetimes as
part of the API. A stored lambda is an ownership relationship wearing a tiny hat.

## Testing Guidance

Tests use Catch2. Tests should clarify behavior and protect design boundaries.
Prefer focused tests that read like behavioral claims:

- given this state
- when this action occurs
- then this outcome follows

FSM-heavy code should cover valid transitions, invalid transitions, guards,
transition side effects, and emitted events.

Event-heavy code should make producers, event contracts, subscribers, and state
changes visible.

Avoid tests that accidentally exercise half the system, rely on unstable timing,
or encode implementation trivia as the contract.

The docs note that there may currently be three failing tests on the author's
machine. Do not assume a failing suite is caused by your change without checking
the baseline.

Improving the test suite is a standing priority. The architecture will only get
more complex, so favor small tests that pin down invariants before the system
gets clever:

- context conversion preserves registry, RNG, entity identity, bus access, and
  the intended log scope
- account/party/member storage keeps references and context handles stable across
  ordinary construction and moves
- event listener RAII removes callbacks before captured objects die
- lambda-heavy flows have tests around the externally visible behavior
- FancyLog keeps its ring-buffer cap, parses markup safely, and degrades unknown
  tags to plain text
- FTXUI projections stay read-only with respect to gameplay authority

## Game And Lore Context

Current design direction:

- 8 accounts.
- 5 parties per account.
- 5 players per party.
- 5 skills per player.
- Autobattler / automated progression loop.
- Field Mouse using Thump is a key early skill-learning image.

The progression loop is roughly: go to an area, fight, get loot, return to town,
heal, craft/maintain gear, progress skills, get consumables, repeat.

Major progression theme: the world evolves through cycles. Early game starts with
mundane weapons, then later introduces magic, modern weapons, and cyber/lazer
weapons. Older defenses can become invalidated by later chapters.

Armor filigree is experience-bound armor progression. Gear has memory by Cycle:

```cpp
effective_filigree = armor.filigree[current_cycle]
```

Only filigree relevant to the current Cycle is active. Higher-tier armor has
higher caps and base absorption; lower-tier armor masters quickly but caps out
earlier. Upgrades extend potential rather than replacing earned experience.

Item slots currently described:

- Chest, helm, boots, gloves, belt.
- Cape.
- Necklace.
- Two rings.

Currency mentioned: Darrin-mark.

The brainstorm file describes a world cadence based on two moons and a visitor:
Runner, Elder, and Visitor cycles. Treat it as lore/design material, not settled
engine policy, unless code or docs promote it.

## Documentation Map

Start with:

- `README.md`
- `docs/tour/index.md`
- `docs/tour/architecture.md`
- `docs/tour/event-flow.md`
- `docs/tour/development.md`

Foundation docs:

- `docs/tour/foundations/ecs.md`
- `docs/tour/foundations/event-driven.md`
- `docs/tour/foundations/fsm.md`
- `docs/tour/foundations/raii.md`
- `docs/tour/foundations/unit-testing.md`
- `docs/tour/foundations/lambdas.md`

Fairlanes-specific docs:

- `docs/tour/fairlanes/grand_central.md`
- `docs/tour/fairlanes/context.md`
- `docs/tour/fairlanes/systems.md`
- `docs/tour/seerin/combat_engine.md`
- `docs/tour/fairlanes/widgets/combatant.md`
- `docs/tour/fairlanes/widgets/account_battle_view.md`
- `docs/tour/fairlanes/widgets/fancy_log.md`

Library notes:

- `docs/tour/libraries/entt.md`
- `docs/tour/libraries/catch2.md`
- `docs/tour/libraries/boost_ext_sml.md`
- `docs/tour/libraries/eventpp.md`

Lore/design brainstorm:

- `brainstorms/a_tale_of_two_moons_and_a_comet.md`


## Libram, Bestiary, and Monster Rules

The per-member `Grimoire` remains the collection of learned ranked skills and
their forgotten-skill history. The account **libram** displays only witnessed
skill descriptions. The **bestiary** displays encountered monsters with links
for witnessed skills and `--` for declared but unwitnessed skills. Discovery is
account-scoped for the game session and populated by `MonsterEncountered` and
`SkillWitnessed` party events. `AccountData` owns the journal and scoped
listeners; attract-demo
construction explicitly disables those listeners. Do not populate discovery
from rendering, character learning, or the attract demo.

Monster declarations can carry ordered decision rules. `EncounterData` obtains
a skill-and-target decision before scheduling it; conditions must match the
same target. See `docs/libram-bestiary-plan.md` for rule semantics, supported
status consumption, initial monster policies, and the ordered implementation
milestones. Keep this document current when changing the policy contract.

Monster flavor descriptions live in the Ruby content declarations, are required by
content validation, and render in the bestiary once the monster is encountered.
They do not reveal or populate witnessed skill links.

Skill descriptions must report actual implementation numbers, damage channels,
targets, rank scaling, and status duration/removal conditions, including lethal
effects with no timeout. Update descriptions alongside behavior; verify C++
execution rather than inferring effects from tags. See the skill description
requirements in `docs/tour/development.md`. The libram explicitly identifies
current values as having had no balance passes.

Monster declarations require explicit cycle membership (`origin`, `resonance`,
`conflict`, or `singularity`). Generated MonsterStats exposes `fl::primitives::Cycle`;
the manifest includes membership and the content balance report includes all four
cycle counts. These are content-planning assignments, not encounter gating.
See `docs/tour/development.md` for the contract.

## Planned Account Raids

`docs/raid-design.md` is the evolving raid requirements reference. Raids are
planned shared encounters for all five account parties. One party wiping does
not end them: all enemies dead with player survivors means account-wide victory
(including wiped parties); all characters dead means defeat. Mutual extinction
is defeat and unlocks a dedicated raid-only mutual-destruction achievement.
Start victory loot planning at two raid-exclusive drops per participating party
(ten for five parties), with trinkets a tentative item category. Raids also gate
progression Cycles in addition to recurring celestial encounters. Account-calendar
pause during raids is a design direction. Visitor arrival automatically triggers
the raid and cannot be banked. The dedicated screen gives the boss the top third
and all five parties their own lines in the bottom two thirds simultaneously.
Characters retain current HP and death state: no healing or resurrection.
Old combat statuses, visuals, listeners, and scheduled status work are cleared,
not transferred. Targeting uses encounter-relative candidate helpers across all
participating allies/enemies, not home-party enumeration. Start immediately at
day zero for now; consume the arrival once and allow no retries before the next
Visitor. A future day-one start is planned. Reward distribution and remaining
arrival mechanics are open. Update this document as decisions settle;
do not treat proposed policies as implemented behavior.

`docs/statistics-achievements-design.md` starts the statistics/achievement design.
No runtime tracker or achievement system exists yet. Proposed foundations count
resolved gameplay facts, keep shared raid results separate from party credit,
and exclude attract-demo activity. Per-account records and save-wide milestones are both required. Persistence,
specific milestones, and achievement rewards remain open; do not treat other
proposals as settled requirements.

Statistics and achievements MUST integrate through the project event system:
typed gameplay facts, scoped statistics/achievement listeners, and explicit
unlock events. No direct gameplay-to-tracker calls, UI polling, or log parsing.
Raid summoning removes all participants from current combat and deliberately
keeps skills successfully acquired by observation there, without requiring an
old-fight win. Timing this extraction is an intentional loophole. Give summoning
an explicit event-driven exit/retention contract rather than a fake victory;
settle old pending-skill subscriptions before raid outcomes can affect them.
Preserve HP/death state, clear old combat statuses, and prevent old encounter
actions from continuing. Use helpers such as FriendlyPossibleTargets to scale
normal and raid targeting automatically; keep skill-specific eligibility and
single-target/group behavior on top of encounter-wide candidates.

Target helpers are iterator-based ranges, not eagerly allocated lists:
FriendlyPossibleTargets / FriendlyDeadPossibleTargets and EnemyPossibleTargets /
EnemyDeadPossibleTargets select encounter-relative side and living/dead state.
Exclude invalid entities; preserve skill-specific filters. Ranges borrow encounter
storage and must not survive cleanup, raid transfer, or be captured by delayed
work. Specify invalidation rules; snapshot entity IDs before effects that can
structurally mutate or destroy the encounter, then revalidate at execution.

Implementation progress: `fl::targeting::PossibleTargets` supplies the four lazy
ranges; typed status adaptors compose with them. Existing skill/monster targeting
uses these ranges. `PartyData::summon_to_raid()` emits `PartySummonedToRaid`, retains
pending learned skills, and cleans the old encounter without victory/healing.
The account raid controller, Visitor scheduling, and raid view are still pending.

`EncounterCtx` now owns combat authority within EncounterData; party contexts
convert to their active encounter context. AccountData owns RaidData, and parties
borrow its encounter while their loops pause. RaidStarted/RaidResolved use the
account RaidBus. Shared outcomes are decided after a complete beat; partial party
wipes do not clear scheduled work or provisional skills. Normal kill loot is
suppressed in raids. Visitor scheduling and the dedicated view are pending.

## Account raid progression

`AccountData` subscribes to world beats and owns an independent `WorldClock`
calendar. It advances either its shared `RaidData` combat or ordinary party loops.
Visitor arrivals start immediately on day zero and consume the occurrence; account
calendar and party recovery pause until collective resolution. Attract mode calls
`innervate_event_system(false)` to exclude Visitors. Do not separately hook normal
parties to the global beat bus: the account now controls forwarding order.

The first raid screen is `RaidView`, selected by `RootComponent` for an active
account raid. Its compact `Combatant` rows must keep all 25 characters visible at
80x24. Do not put the floating root help/metrics panel over this roster. Gameplay
moon chrome displays the selected account's next unconsumed Visitor countdown.

Raid records are event-driven: `RaidStarted` / `RaidResolved` update account
`RaidStatistics`; `RaidRecorded` follows committed records and feeds save-wide
`RaidMilestones`. Mutual destruction unlocks `RaidMutualDestruction` once through
`AchievementUnlocked`. These are session records pending persistence design.
Attract construction separately disables progress subscriptions.

Normal encounter construction emits `PartyCombatStarted` after both teams are
populated. Root-owned scoped listeners dismiss the selected account's resolved
raid screen when any of its parties resumes normal combat; navigation is applied
on the next frame. Other accounts and live raids cannot trigger this dismissal.
Enter and the five-minute wipe-result timeout remain available during recovery.

Important progression notices are driven by typed `BiomeUnlocked` and
`CycleUnlocked` party events, and the existing `AchievementUnlocked` bus. The
root owns a queued, colored notice overlay that rises from lower right to upper
right. Space or Enter acknowledges one notice and is consumed before normal
input handling. Each floor-9 clear in the ordered Origin route emits
`BiomeUnlocked` for the next biome (Woodland, Plains, Murky Swamp, Caves, then
Desert); cycle unlock producers are future work.

Normal client startup now uses the first story slice: a day-zero Visitor defeats
an empty party, revealing the Ruby-authored **Recruit a hero** objective. `o`
opens Objectives and `v` opens the Village/pub/dialogue screen when normal keys
are active. Generated `fl/generated/story_content.hpp` holds typed objective,
dialogue, and event tables; `docs/tour/generated/story-events.md` lists declared
events without handlers. `ObjectiveSystem` owns session-wide facts and listens
to raid and party events; dialogue choices emit `StoryFact` on its bus. The first
two mouse victories fund the village hide purchase, which uses normal loot and
equip events and reveals the second volunteer. The `sandbox` console command
confirms a fresh 8x5x5 setup and warns that story progress cannot be recovered.
The Ruby story DSL also emits an `origin_opening` autoplay route with typed wait
facts and actions. `--story-autoplay` follows those steps after account beats;
manual play remains the default. Keep the generated route aligned with the
handwritten Objective System and test it on production beats.
Autoplay also auto-acknowledges each queued achievement-style notice after
30 seconds of wall time; manual Space/Enter acknowledgement remains available.
The presentation keeps cleared notices in order with enqueue, display, and
clearance timestamps rather than discarding them.
Leaving attract mode with Enter presents a manual-story/autoplay picker with a
toggle hint. `a` toggles story autoplay during normal input. `--replay` returns
through its dedicated recording path before the picker or story game is built.

Collective victory calls `RaidLootSystem` once, granting two exclusive collectible
`RaidTrinket` entities per participating party before `RaidLootAwarded`. Wiped
parties receive the same allocation. These items currently have no equipment slot
or combat bonus. Definitions/effects and progression-gate rules remain open.

## Compile-time dependencies

Manyfold owns locked repository resolution, battlefield mesh and atlas cooking,
Ozz archive compilation and decoding, and binary embedding. Fairlanes
declares the asset closure in `assets/mobile/asset.rb` and composes gameplay
visuals in `assets/mobile/battlefield.rb`. Install the two pinned artwork
repositories before configuring SDL or animation-test builds. See
`docs/manyfold-assets.md` for package ownership, overrides, and verification.

The first combat regression fixture is `woodland_mouse_duel`. The separate
`fairlanes_regression` executable advances production world beats without wall
time; `fairlanes --replay` re-simulates a versioned recording in the existing
party combat view and checks ordered events. See `docs/combat-regression.md`.

Use `scripts/regress` as the preferred regression workflow for people and
automated agents. Start with `scripts/regress compare <fixture>` for concise
correctness, balance, and mechanic summaries. Use `--seeds` only to identify a
specific run, then `scripts/regress inspect <recording>` with an encounter,
skill, or mechanic filter. Read a full JSON recording only when the focused
timeline is insufficient. `scripts/regress verify` captures successful build
and test output to `build-linux-debug/regression-artifacts/logs`; on failure it
prints the focused diagnostic, original exit status, and complete log path.
Do not repeatedly print full build logs or recordings into agent context.

Origin recruitment is account-owned, event-operated progression. The Ruby DSL
generates twenty biome milestone opportunities (floors 5/25/50/75 for parties
1/2/3/4) and five party-five completion opportunities. `PartyData` commits and
emits floor clears; `AccountData` resolves durable opportunity state and owns
party creation and validated roster commits; the Objective System routes
Village requests. Alderion and Bramblethorn consume two party-1 slots, so two
excess floor-5 opportunities remain Available rather than being discarded.
Use `scripts/regress recruitment`; see `docs/recruitment-progression.md`.

Generated content also includes special gear, resolved 100-floor tower data,
and typed Ruby-authored regression setup. Gear declarations support Attack,
Armor, Max HP, and per-channel resistances through `EquipmentBuilder`.
Effective combat stats read currently equipped items, so swapping does not
stack bonuses or heal. An explicit tower floor goes through `EncounterBuilder`
while ordinary spawn selection remains unchanged. The generated floor manifest
is `docs/tour/generated/floor-manifest.md`. The first authored slice runs
Woodland floors 1–10 and awards Mossbound Cape after Plains floor 1. All five
Origin towers are playable through sequential floor-9 unlocks and currently use
temporary 100-floor generated patterns where encounters have not yet been
individually authored. See `docs/origin-woodland-slice.md`. The five towers per
Cycle, their monster skills, and unassigned monsters and skills are generated
from the Ruby DSL into `brainstorms/biome-tower-map.md`; run
`fairlanes_biome_plan_check` to verify it.

`OriginAutoProgression` is the deliberately narrow strategy controller for each
party in the story account. Party and account events only mark evaluation
pending; controllers evaluate after the account production beat, then use
normal tower selection and recruitment requests. The story autoplay toggle is
global across these controllers, and parties unlocked while it is active
inherit automatic mode. A controller does not construct encounters, own tower
state, optimize parties, or plan later Cycles. Manual and auto combat both
remain on the existing `PartyLoop`. Keep this policy specific rather than
turning it into a generic AI framework. See `docs/party-progression.md`.

Use specific EnTT headers: `entity/entity.hpp` for IDs/null, `entity/fwd.hpp`
for declared registry/handle references, `entity/registry.hpp` for registry
operations, and `entity/handle.hpp` for constructed handles. Avoid the umbrella
`entt/entt.hpp`. Keep content identifier enums separate from ECS/status/rendering
implementations so generated metadata remains cheap to compile.

## Profession economy

Characters own `ProfessionExpertise` and `SkillStudy`; parties own one
`PartyActivity` assignment; `AccountEconomy` owns shared materials, finished
products, and production objectives. `ProductionSystem` advances gathering,
crafting, and study from the existing account `WorldClock`, with committed
recipe inputs consumed once when an operation begins. Crafted equipment reuses
the normal equipment builder and records creator/material provenance. Ordinary
Observe learning remains immediate, while only Ruby-declared advanced skills
enter study. The generated production catalog and the canonical contract live
in `design/professions-and-production.md`.

Native GCC/Clang builds default to `FAIRLANES_ENABLE_ENGINE_PCH=ON`. The shared
engine PCH contains only stable third-party headers; generated metadata skips it.
Keep direct includes complete and never add game headers to this PCH. Libraries
using `REUSE_FROM fl_core` must retain matching compiler flags and definitions.
Use `FAIRLANES_ENABLE_ENGINE_PCH=OFF` to check engine includes without it, or
`CMAKE_DISABLE_PRECOMPILE_HEADERS=ON` to disable the existing test PCH too.
See `docs/compile-time-profile.md` for measured costs and profiling controls.
