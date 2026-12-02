# Fairlanes mobile frontend

Status: initial development branch; architecture proposal, not a working Android build.

## Product constraints

Android is the first graphical target. Present one account and one selected party at a time. Account ownership, party unlocks, independent activities and shared inventory retain their existing semantics. Selecting another party changes presentation only, never which parties receive simulation ticks.

## Architecture

Use the existing C++20 simulation and generated Ruby DSL content. Do not fork combat, production, progression, autoplay or RNG rules. Keep the desktop TUI and multi-account regression harness supported. Prefer SDL3 for the native window, touch input and initial 2D renderer, with Android packaging via Gradle/NDK; renderer choice remains provisional pending an Android build spike.

Current CMake exposes fl_core, fl_skills, fl_monsters, fl_widgets and fl, but common library linkage currently includes FTXUI. Audit actual source dependencies before separating a platform-neutral simulation target from terminal-specific widgets and app code. Preserve existing native and Emscripten builds. Use host-generated content via FAIRLANES_CONTENT_PREGENERATED_DIR for Android cross-compilation; do not require Ruby on the device. Disable terminal-only and unsupported profiling dependencies in Android targets.

Expose a frontend-neutral read-only snapshot and typed command boundary using existing domain IDs and authoritative simulation operations. UI selection and animation are not simulation state. Rendering must not mutate the ECS or consume simulation RNG. Start with one simulation owner and fixed logical ticks independent of display frame rate. Handle Android pause/resume explicitly; do not promise background execution or invent offline catch-up semantics.

## First playable slice

- Native Android package (arm64-v8a initially) that launches and renders a real account using existing initialization paths.
- Touch-accessible party selector, selected party biome/floor, current combatants, HP/ATB and visible combat actions driven by actual simulation events.
- Existing autoplay and manual controls routed through the same command paths as desktop, where available.
- Other unlocked parties continue their normal progression and production while hidden.
- Placeholder geometry or sprites are acceptable; no fabricated combat data in the playable slice.
- Start with a responsive layout, portrait as a provisional default; respect safe areas and system back behavior.
- Android lifecycle smoke test, native deterministic regression tests, and a parity test comparing identical seeds and commands under different frontend selection/render schedules.
- Savegame schema and offline progression are separate explicit design decisions; never silently introduce a mobile-only incompatible save format.

## Completion gates

1. Separate terminal dependencies and preserve desktop regression coverage.
2. Cross-compile and package the authoritative simulation in an Android application.
3. Render real combat and switch between parties without affecting world state.
4. Verify on an emulator or physical Android device, including pause/resume and touch.
5. Expand to inventory, equipment, production and progression views after the first slice works.

Do not merge a second simulation implementation or a mock UI represented as a working game.
