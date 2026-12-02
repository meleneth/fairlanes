# Mobile 3D combat: specification and phone MVP

Status: approved product direction; implementation pending. Rendering backend and
asset mesh format are provisional until the physical Android spike passes.
This extends [mobile frontend](mobile-front-end.md) and
[mobile composition](mobile-composition.md); it does not replace the simulation.

## Accepted requirements

- Real textured 3D chibi combatants in world space, not sprites, billboards or
  portrait cards. Detailed stylized surfaces, not pixel art.
- Elevated camera behind heroes, looking toward enemies facing the heroes.
- Modular, independently replaceable meshes: body/head, hair, hats (including
  protruding geometry), scarves, armor pieces, weapons, shields and decorations.
  Attachments must follow their parent pose and be visible from the rear.
- Individual PNG textures are canonical repository assets. Generated atlases
  must never be committed; if used, build them deterministically outside the
  source tree. Do not require atlasing for the spike.
- All five existing biomes (Woodland, Plains, Murky Swamp, Caves, Desert) get at
  least three authored battlefield variants. Use existing background artwork
  as the visual reference for palettes, terrain, landmarks and prop kits.
- Scene recipes, formation definitions, lighting, materials, model declarations,
  attachment sockets and decoration rules are authored in Ruby DSL. Generate
  typed C++ content at build time using the established host-codegen approach;
  no Ruby interpreter on Android.
- Terrain is fixed per variant; only decorative placement is procedural for now.
  Fixed landmarks and constraints are part of the authored scene. Random
  decorations must not alter gameplay geometry, obstruct combatants or intrude
  on the protected camera/engagement lanes.
- Randomly select a battlefield from the encounter's biome once per encounter.
  Selection and formation geometry belong to the authoritative simulation,
  not the renderer. Persist the chosen stable ID for the encounter lifetime.
- Normally six positions per side: three front, three rear. Ordinary party size
  remains five; the spare capacity accommodates future summons. Do not implement
  summoning, reserves or extra roster members in this work.
- Battlefield constraints can scrunch the formation into as little as half
  its normal usable physical area while retaining deployment capacity. Spatial
  AOE should become more effective through proximity, not an arbitrary damage
  bonus. Keep range and radius in simulation units, independent of camera zoom.
  Exact skill targeting policies and occupant assignment remain separate work.

## Architectural boundaries

Reuse the C++20 engine, EnTT, existing typed events and SML. Keep simulation
independent of renderer, animation clock and platform lifecycle. A read-only
presentation snapshot carries encounter identity, formation positions, stable
combatant handles, equipment appearance keys, HP/ATB and relevant events.
Use existing narrow contexts and root ownership rules. No gameplay mutation or
combat RNG consumption from scene drawing. Animation machines consume events;
they never delay resolution or dictate combat outcomes. On encounter changes,
party selection or resume, reconcile visuals with the authoritative snapshot.

Use a reproducible independent selection stream for battlefield choice, and
a separate derived cosmetic seed for scatter. Define stable seed derivation,
ordering and units; never depend on unordered iteration, wall time or frame
count. Preserve TUI/headless operation without loading graphical assets.
Introduce spatial effects deliberately with regression coverage, not as a
side effect of rendering the first scene.

## First milestone: physical Android rendering spike

Goal: prove a real, textured, depth-tested 3D battlefield is viable on the
user's Pixel using the existing Android app, before building fifteen scenes
or a complete character catalog.

Current mobile entry point uses SDL_CreateWindowAndRenderer / SDL_Renderer,
not an explicit Vulkan pipeline. Investigate the pinned SDL3 version and Android
build first. Preferred candidate is SDL GPU with its Vulkan backend on Android;
do not treat backend availability as verified. Preserve SDL window/input and
existing simulation. Choose a single coherent GPU/swapchain owner and a supported
way to compose existing 2D UI; do not attach independent competing renderers
to the same swapchain. A debug-only selectable scene path or separate probe
target is acceptable if needed to isolate the backend. Keep the playable path
available on failure.

### MVP scope

1. Create GPU device and swapchain, compile/package a minimal shader pair,
   depth buffer and textured mesh pipeline. Report actual backend, init
   failures and capabilities in an on-screen debug overlay (ADB not required).
2. Draw one fixed Woodland test clearing with a ground mesh, light, camera,
   and a few reusable authored props. Use existing background as art reference.
3. Render one real textured chibi humanoid facing away from the camera and
   one chibi enemy facing it. Use actual 3D meshes, normals and UVs. A simple
   stylized prototype rig is sufficient; no final-quality animation required.
4. Prove independently loaded helmet, weapon and shield meshes attached via
   named transforms. Debug toggle swaps/removes a piece without replacing
   the base mesh. PNG textures must be separate source files.
5. Use a small Ruby scene declaration and generated data for camera, terrain,
   formation anchors and prop placements. Show six available anchors per side
   in debug mode; demonstrate standard and compressed spacing without changing
   existing live combat rules.
6. Wire the selected party's actual heroes/enemies to the scene using the
   existing combat presentation seam, initially sharing prototype assets.
   Never present fabricated stats as gameplay. Preserve party switching,
   HP/ATB, inspection and existing controls in the integrated playable path.
   A standalone renderer probe may use explicitly labeled fixtures.
7. Package via existing Android build/staging APK flow. Retain desktop
   development and tests. Do not assume a successful emulator run proves
   physical GPU compatibility.

### Acceptance on the phone

- Install/launch on the physical Pixel; no blank screen, crash or missing assets.
- Textured 3D meshes visibly occlude correctly; camera is elevated party-rear.
- Equipment swap visibly changes geometry; no baked full-character sprites.
- Portrait and landscape fill usable space, with correct aspect and touch.
- Switching parties, background/foreground and repeated scene creation do not
  crash or leave stale render state. Device/resource cleanup is explicit.
- Overlay shows backend, frame time/FPS, drawable size and useful failure
  diagnostics. Record actual performance; target 30 FPS provisionally, aim for
  60 where practical, and measure before imposing art budgets.
- Existing gameplay and native regression tests remain green. Add headless
  tests for scene data, attachments, formation geometry and deterministic
  decoration placement as those seams land.

A GPU failure is a result: record the actual error and evaluate a compatible
backend before expanding scope. No claims of phone acceptance without the
user's physical-device smoke test.

## Assets and scene content

Proposed mesh interchange: glTF 2.0 with external PNG textures; verify loader,
shader and packaging cost in the spike. External mesh buffers are source
assets when needed. No embedded texture-only canonical GLB or committed
generated atlas. Use shared skeletal rigs and named socket transforms; rigid
attachments first, skinning after the basic device proof. Avoid character
classes or innate roles not permitted by canonical character design.

Suggested tree (adapt to actual existing asset paths after inspection):

    assets/combatants/rigs/
    assets/combatants/parts/
    assets/environments/<biome>/terrain/
    assets/environments/<biome>/models/
    assets/environments/<biome>/textures/
    scripts/content/battlefields/

Keep model/texture provenance and license with source assets. Build packaging
must include referenced files and fail clearly for missing required assets.
Keep generated GPU artifacts in build output; optional atlas generation is
deterministic and must be ignored by Git.

Illustrative DSL, not a frozen API:

```ruby
battlefield :woodland, :ancient_grove do
  terrain :ancient_grove_ground
  camera :elevated_party_rear
  lighting :woodland_canopy

  formation :standard_3x2 do
    width_scale 0.65
    depth_scale 1.0
  end

  landmark :ancient_oak, at: [-6, 0, 8]
  decorate :ferns, count: 12..24, zone: :perimeter
  decorate :mossy_rocks, count: 3..8, zone: :perimeter
end
```

Validate unique IDs, asset references, valid zones, positive dimensions,
minimum usable area (50% of normal), six non-overlapping legal positions per
side, and exclusion zones for randomized props. During the Woodland-only
prototype allow incomplete biome catalogs explicitly; require three or more
variants for every biome before content completion. Exact meshes, dimensions,
lighting and distribution weights are implementation proposals, not approved
balance values.

## Subsequent slices

- Finish renderer/UI composition and lifecycle after the device gate.
- Establish the complete modular humanoid rig and reusable equipment library.
- Integrate seeded battlefield choice and authoritative formation geometry;
  preserve legacy combat until spatial targeting is deliberately introduced.
- Expand Woodland to three fixed terrains using shared decoration assets,
  then all remaining biomes to at least fifteen total variants.
- Map actual equipped items and monster identities to appearances; support
  SML idle, attack, cast, hit and death presentation with overdrive reconciliation.
- Add spatial AOE policies and tests in a separate gameplay change.
- Profile device memory/frame time and add build-only atlas/mesh optimization
  only where useful.

## Explicitly out of scope for the device MVP

Full animation library, fifteen polished environments, final monster catalog,
savegame changes, summon mechanics, new combat balance, procedural terrain,
and a general-purpose engine. Do not block the first physical APK on these.

Open implementation choices: final backend, glTF loader, orthographic versus
narrow perspective camera, shader/material feature set and asset budgets.
The phone spike should settle the relevant technical choices with evidence.
