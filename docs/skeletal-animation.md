# Battlefield skeletal animation

The SDL battlefield and combat inspection share each visible actor's pose. The
chibi hero, Grass Wolf, Moss Wolf, and Trench Wolf use articulated rigs. The
bestiary continues to show static model previews. The battlefield keeps its
existing decals, flashes, status particles, and Flame Wave effect. Press **F8**
in the SDL client to display joints, parent links, sockets, clip phase, and active
layers over the battlefield.

## Author a skeleton and bind parts

Skeleton families live in [rigs.rb](../assets/mobile/animation/rigs.rb).
The [woodland scene](../assets/mobile/scenes/woodland.rb) binds the existing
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

Clips live in [clips.rb](../assets/mobile/animation/clips.rb). Use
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

Skill cast starts select an attack or casting clip using the existing skill
visual archetype. Observe leaves the base state alone. Damage stages a masked
hit layer without interrupting an action. A cast can interrupt an attack.
An attack during a cast and repeats of an already active base action are
ignored. One reaction per layer runs at a time. Equal-beat facts use simulation
dispatch order, with cast priority over attack, and death clearing every
reaction and interrupting the base state. Revival restores idle. Freeze holds
the displayed pose while elapsed-time completion continues. Thaw samples the
current pose, and an encounter ending clears transient layers and frozen state.
A cast or attack that completes enters idle at its exact deadline, before
sampling the remaining elapsed time. Additive layers complete on their own
deadlines. A completed death holds its final pose. Due playback boundaries are
resolved before a domain event at the same timestamp. A clip rate change anchors
the elapsed clip, blend, and layer time before applying the new rate.

The simulation scheduler still commits whole beats. Presentation reads the
same scheduler's fractional carry along with the committed beat. Dividing by
the unscaled beat frequency yields continuous presentation seconds, advancing
at the current simulation multiplier. The scheduler preserves its existing
reset rules for pending simulation work. When a reset discards pending work,
it anchors presentation at the already-visible fraction so rate changes and
background suspension cannot move it backward. Capped simulation catch-up
limits presentation to the next undispatched beat boundary.

Combat and lifecycle events capture a beat and presentation timestamp at
dispatch. All occurrences in a committed beat share its logical boundary and
are consumed in dispatch order. Outside beat dispatch, events use the current
fraction. SDL applies elapsed time up to a control input's timestamp before the
input changes rate or pause state. Late input whose timestamp has already been
sampled takes effect at the current input boundary. The SDL client samples ozz
at the current presentation time once for the battlefield and inspection
portrait. Encounter changes reset transient playback while keeping the session
clock. Switching sessions uses the selected session's timeline. Explicit beat
replay provides logical occurrence timestamps without reading the renderer or
a wall clock. Existing decals and spell effects
continue to use their simulation-authored time.

## GPU skinning boundary

Ozz already supplies model-space joint matrices and the runtime provides
inverse bind matrices. A skinned mesh can add vertex joint indices and
weights alongside position, normal, and UV. Its palette would multiply each
current model joint by its inverse bind matrix and upload the result to a
skinning shader. The renderer would apply the same actor world transform once.
That extension can share skeleton assets, clip clocks, layer blending, and
pose ownership with rigid attachments. Ozz's runtime also includes its aim
and two-bone IK jobs for future pose correction before matrix submission.
