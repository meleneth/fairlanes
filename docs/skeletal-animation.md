# Battlefield skeletal animation

The SDL battlefield and combat inspection share each visible actor's evaluated
pose. The [coverage matrix](animation-coverage.md) lists all 72 declared
creatures, the raid, the training dummy, and the modular hero model. The
bestiary continues to show static model previews. Battlefield decals, flashes,
status particles, and Flame Wave use their existing art and effect timelines.
Press **F8** in the SDL client to inspect joints, bindings, clip phase, and layers.

See [Battlefield asset compilation](manyfold-assets.md) for the SDK and local verification.

## Author a skeleton and bind parts

The humanoid family lives in the [chibi package](https://github.com/meleneth/manyfold-chibi-fantasy).
The Fairlanes wolf family lives in [rigs.rb](../assets/mobile/animation/rigs.rb).
Creature catalogs sit alongside it, grouped by the first biome that uses each kit.
Their `articulated` declarations name parent joints, absolute model-space pivots,
and exactly one joint per mesh part. The compiler converts absolute pivots into
parent-local bind transforms.
The [battlefield asset declaration](../assets/mobile/battlefield.rb) binds the existing
geometry and equipment to those families. A family has one root, named child
joints, and optional sockets. Joint and socket names share one namespace.
Declaration order need not match hierarchy order.

```ruby
skeleton :example do
  bone :root
  bone :spine, parent: :root, translation: [0, 0.75, 0]

  mirror :left, :right do
    bone :shoulder, parent: :spine, translation: [-0.45, 0.20, 0]
    bone :hand, parent: :shoulder, translation: [0, -0.40, 0]
  end

  socket :main_hand, bone: :right_hand, translation: [0.08, 0, 0.12]
end

model :example_hero do
  skeleton :example, proportions: { spine: { translation: [0, 0.85, 0] } }
  part :blade, shape: :box, mesh: :sword, texture: "characters/parts/sword",
       at: [0.65, 0.96, 0], size: [0.14, 0.71, 0.13], material: :metal,
       attach_to: :main_hand, offset: { translation: [0, 0, 0.03] }
end
```

Fairlanes model space is right-handed with +X to the model's right, +Y up,
and +Z forward. Positions are in existing battlefield model units. Rotations
are degrees and act around X, then Y, then Z on column vectors. The DSL converts
them to normalized XYZW quaternions. Transform composition applies scale,
rotation, and translation in that order. Default translation and rotation are
zero, and scale defaults to `[1, 1, 1]`. Scales must remain finite and positive.

A mirror block authors the first orientation as given and reflects it across
X for the second orientation. It negates X translation and Y and Z rotation
angles. Scale is preserved. A parent declared in the block receives the same
side prefix, while a parent outside the block keeps its name.

Part placement defaults to `space: :model`. Keep the previous `at` and `size`
to reuse a mesh authored in the model's rest coordinates. The runtime captures
the inverse joint bind pose when loading the rig. Optional `offset:` is a
translation, rotation, or scale in the attachment's local socket frame. With
`space: :socket`, the authored `at` and `size` are directly socket-local.

For a model-space mesh, the submitted matrix is
`world × joint_model × socket × offset × inverse(socket) × inverse(bind_joint) × mesh_local`.
With an identity offset, the bind-pose result is `world × mesh_local`. For a
socket-space mesh, the submitted matrix is
`world × joint_model × socket × offset × mesh_local`. The SDL mesh submitter
applies the inverse transpose to normals and preserves the texture coordinates.
Hostile facing is a half-turn about Y. Character proportions and facing are
applied once in the model's world matrix.

To rig another creature, declare its family or reuse one whose joints fit the
existing model. Associate every part with a socket or joint. Multiple model
variants can reuse one rig. A `proportions:` map changes named rest transforms
while preserving topology and producing a separately named rig asset. Model
instances can inherit mesh bindings across variants of the same family. Give
each variant the existing materials and textures. Bind the creature's model
through the existing `monster_model` mapping and use the debug overlay to
inspect the pivots.

## Author a clip

The chibi package authors the five base humanoid clips. The Fairlanes
[clip catalog](../assets/mobile/animation/clips.rb) and the biome catalogs
author creature and gameplay-specific clips. Creature pose sheets can use `phrase` to write sparse delta poses
by time while keeping all ordinary track validation. Use
`animation_catalog` to read a separate clip file during rig generation. A
clip targets one skeleton family and is compiled for each used variant of that
family.

```ruby
animation :example_swing, skeleton: :example, role: :attack,
          duration: 420, transition: 60, rate: 1 do
  track :right_shoulder do
    keyframe 100, rotation: [-25, 0, 18]
    keyframe 220, rotation: [50, -30, -10]
    keyframe 420, rotation: [0, 0, 0]
  end
  marker :follow_through, 220
end

animation :example_hit, skeleton: :example, role: :hit, layer: :impact,
          additive: true, duration: 200, transition: 35, mask: { spine: 0.8 } do
  track :spine do
    keyframe 70, rotation: [-12, 0, 0]
    keyframe 200, rotation: [0, 0, 0]
  end
end
```

Durations, transitions, keyframe times, and marker times are in milliseconds.
Playback rate is a multiplier. A regular track adds translation to the
variant's local rest translation, postmultiplies the local rest quaternion by
the authored rotation delta, and multiplies the local rest scale component by
component. An additive clip encodes deltas directly. Its default local values
are zero translation, identity rotation, and unit scale.

Channels are independent. A missing channel starts and remains at its default.
A channel whose first authored key is after time zero starts at its default,
then interpolates to that key. The last value holds through the clip's end.
Positions and scales interpolate linearly and ozz interpolates quaternions
along the short rotation path. With `loop: true`, playback wraps at the clip
duration. Author matching endpoints for a seamless loop.

Built-in roles are `idle`, `attack`, `cast`, `death`, and `hit`. Idle
loops, attack and cast are finite, death holds its last frame, and each hit
role is a finite additive layer. An additive clip needs a layer name other than
`base`. A nonempty mask gives unlisted joints a weight of zero. Without a
mask, every joint receives full layer weight. Layers blend in lexical order by
layer name. Appending a library clip without
a role allows the presentation system to select it by name for a compatible
attack, cast, or additive layer. Presentation playback events carry the actor,
clip, playback instance, and logical time. A finite clip publishes completion
once if it reaches its end. Interrupted and destroyed clips release their
cursors and any unreached boundaries.

Marker events cover crossings since the previous evaluation. For loops they
can contain an inclusive first and last crossing with the spacing between
them, so a long frame needs at most one report per authored marker between
completion boundaries. A marker at the duration belongs to the ending cycle
and a marker at zero belongs to the starting cycle. If both are authored, both
are reported at the shared wrap boundary. Reports for an actor are ordered by
first crossing within each update segment, with the base layer then lexical
layer order breaking cross-layer ties. Consumers can use the timestamps and
spacing when they need to enumerate a batch.

## Asset generation and ownership

The Ruby stage validates declarations before writing versioned text. It reports
the family, model, clip, and offending field where applicable. The native
compiler remaps named tracks to ozz's joint order and uses the offline skeleton
builder, animation optimizer for base clips, and compressed animation builder.
The resulting little-endian archive uses a Fairlanes version header and ozz
serialization tags. CMake embeds it in the application. The mesh generator
runs through its existing Ruby compiler and only changes generated model data
when geometry, materials, or bindings change. Editing the separate clip
catalog leaves model geometry generation and texture packing independent.

CPM pins ozz-animation 0.16.0 by release and SHA-256. Native builds compile the
host tool with the native compiler. A cross-build configures the tool in a
separate, incremental host build using Ninja. The Android image provides the
host compiler, Ninja, Ruby, and SDK CMake 3.31.6. The application links the
runtime library and uses the embedded archive. Ozz uses its reference math
implementation on ARM64 in this release. [ozz-animation 0.16.0](https://github.com/guillaumeblanc/ozz-animation/releases/tag/0.16.0)

The battlefield owns one immutable rig library. Its presentation EnTT registry
owns model roots, attachment entities, `SkeletonRef`, `AnimationPlayback`,
and `SkeletonPose`. Each independently animated root owns its own ozz sampling
contexts, contiguous SoA locals, blending buffers, and model-space matrices.
A mesh part owns a resolved `BoneAttachment` with a joint index, local bind
transform, versioned owner handle, and skeleton assignment identity. Equipment
replacement updates relevant parts and preserves playback and sampling contexts.
The dominant update work is proportional to visible rig instances and their
joints. Geometry staging buffers are reused across draws.

## Events and clock

Scene entry seeds the selected party and its current encounter. Navigation,
session, and party selection close and reopen that scope explicitly. Thereafter
the owned RAII subscriptions queue ordered facts from the selected party,
account raid bus, and combat visual stream. An actor entering the scene starts
in idle or at its settled death pose based on its initial state. The model
system applies the queue
after the simulation dispatch returns. Encounter starts carry the enemy handles
and arena. Encounter exit releases enemy roots and ends transient hero playback.
The party's recruitment and transfer boundaries add or remove the affected actor.
Equipment events carry the affected slot. Hostile flee removes its actor even
while the encounter keeps the simulation handle for settlement. The battle
viewport reads the resulting presentation actors to lay out the scene.

Skill cast starts select a compatible clip from the generated routing table. The
[action declarations](../assets/mobile/animation/actions.rb) classify each skill
as a physical attack, cast, ranged attack, guard, support, flee, or observation.
Monster-specific routes can choose a different clip for the same skill. Hero
attacks can use the committed loadout's blade, axe, staff, bow, or unarmed motion.
The Ruby generator checks all declared monsters, actions, joints, clips, masks,
and equipment sockets. It accounts for the combat selector's Observe and Thump
alternatives. Adding a monster or skill without motion coverage fails generation.

Actor identity deterministically selects an idle clip and a starting phase.
Flying models keep a masked wing layer under their actions. Damage stages a
masked hit, and a committed direct attack miss stages an evasion pose. Combat's
misses currently come from accuracy effects. The pose adds no dodge rule.
Death interrupts playback and clears every layer. Party recovery triggers a
hero revival clip. Party victory and XP level gains trigger celebration and
a level-up layer. Celebration and level-up can finish after encounter cleanup,
and a new attack or cast can interrupt the celebration or revival. Cast finish
releases playback priority, so a later skill can interrupt visual follow-through
even when the simulation is sped up. Freeze holds
the displayed pose while elapsed-time completion continues. Thaw samples the
current pose. Completion boundaries are resolved before domain events at the
same timestamp.

The scheduler dispatches whole simulation beats and records fractional elapsed
time for animation. In SDL, a scheduled beat contributes its unscaled wall
interval at the current simulation rate. A rate change preserves elapsed time
and changes the spacing of future simulation events. Pausing pauses the clip
clock, and an explicit replay beat contributes the canonical interval. The
clock stops at the next undispatched beat during capped catch-up. SDL samples
ozz at that continuous timestamp once for the battlefield and inspection
portrait. The renderer does not advance animation on its own, and animation
events never wait on pose sampling to resolve gameplay.

## Inspection ownership

A battlefield actor root stays in the presentation EnTT registry while the
battlefield or the inspection selection owns it. Both views submit meshes
from that root and share its animation playback, pose, and socket bindings.
Removing the actor from the battlefield releases its battlefield slot.
Changing or closing inspection releases its selection, and the last owner
releases the root and its parts.

Selecting an actor copies the inspectable stats, skills, and effects into a
component on the presentation root. A scoped observer refreshes those values
at committed detail-change events. Death leaves the selection intact and
starts the normal death clip. Encounter teardown publishes
`CombatantRetiring` before destroying its combatant. The observer captures
the final details while the source is readable, and the ordered presentation
queue then disconnects the root from that source handle. Subsequent scenes
can reuse the simulation handle while the inspection still displays the
original actor. Revival of a live source continues through the same shared
playback. The inspection draw reads the presentation registry alone.

## GPU skinning boundary

Ozz already supplies model-space joint matrices and the runtime provides
inverse bind matrices. A skinned mesh can add vertex joint indices and
weights alongside position, normal, and UV. Its palette would multiply each
current model joint by its inverse bind matrix and upload the result to a
skinning shader. The renderer would apply the same actor world transform once.
That extension can share skeleton assets, clip clocks, layer blending, and
pose ownership with rigid attachments. Ozz's runtime also includes its aim
and two-bone IK jobs for future pose correction before matrix submission.
