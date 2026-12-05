# Battlefield asset compilation

[assets/mobile](../assets/mobile) is the battlefield authoring directory.
[asset.rb](../assets/mobile/asset.rb) is the entry point for its composition,
materials, scene layout, and model-to-rig bindings. It loads the rig, animation,
and action catalogs in declaration order. The meshes and PNGs remain separate
source files. The battlefield generator and preview/UV tools load the same
declaration.

| Responsibility | Implementation |
| --- | --- |
| Triangulated OBJ parsing and UV/normal reads | `Manyfold::MeshCompiler` |
| Skeletons, clips, transforms, and deterministic rig definitions | `Manyfold::Animation` and `Manyfold::RigWriter` |
| PNG decoding and encoding for authoring, atlas packing, padding, dilation, and UV regions | `Manyfold::Atlas` and `manyfold_add_atlas` |
| Native Ozz compiler, archive format and byte decoding | `manyfold_add_animation_archive`, `manyfold_require_animation_runtime`, and `manyfold::decode_rig_archive` |
| Build-time conversion of the cooked atlas and material PNGs to RGBA8 | `scripts/cook_texture_rgba8.rb` using `Manyfold::Atlas.decode` |
| Embedding RGBA8 textures, the rig archive, and SPIR-V as ELF objects | `manyfold_embed` |
| Model composition, combat action coverage, role and layer indexes, inverse binds, attachments, and playback | Fairlanes |

CPM pins the SDK. The `CPM_manyfold_SOURCE` CMake cache option selects a local
checkout. Android's Gradle configuration forwards the
`FAIRLANES_MANYFOLD_SOURCE_DIR` environment variable to that option. Standalone
Ruby asset tools use the same environment variable and default to the sibling
`manyfold` checkout. Asset cooking requires Ruby on the Linux build host.

The SDK tracks atlas inputs and owns the Ozz compiler target. Linux shares its
Ozz targets between the cooker and runtime. Android links the target runtime
and invokes the separately configured Linux compiler. Fairlanes CMake tracks
the inputs to its composition generator and compiles its own shaders with host
`glslangValidator`. Generated files are written under the build directory.

## Retained interfaces

The global atlas still uses the existing texture identifiers and padding.
The `effects/` exclusion from transparent-pixel color dilation is a Fairlanes
setting. The mobile client embeds each texture as two little-endian 32-bit
dimensions followed by tightly packed RGBA8 pixels. SDL copies the pixels
directly into a GPU transfer buffer. The rig archive stays at version 1.
The gameplay and presentation code consumes
named rigs, clips, sockets, and texture regions through its existing interfaces.
The presentation library owns the embedded archive and uses Manyfold to decode
it before indexing Fairlanes playback roles.

The Fairlanes composition generator remains the single source for models and
their combat mappings. It adapts semantic declarations to the SDK primitives
without duplicating declarations. The typed Manyfold bundle path currently
models standalone meshes, textures, and rigs. Switching packaging can wait
until it can represent the composed models and atlas regions with their
existing identifiers and preserve the renderer's mesh and texture access
patterns. No gameplay or presentation changes are required for the current
embedded path.

## Local verification

From Fairlanes, use the sibling checkout when testing local Manyfold changes.

```sh
cmake -S . -B build-linux-debug -DCPM_manyfold_SOURCE="$(realpath ../manyfold)" -DFAIRLANES_BUILD_SDL=ON
scripts/build
scripts/build --test
scripts/regress compare woodland_mouse_duel --no-build
./build-linux-debug/fairlanes_mobile
```

If the previous build's rig archive still exists, compare it against the new
cook using the same Ozz version.

```sh
cmp build-linux-debug/animation/battlefield_rigs.ozz \
    build-linux-debug/manyfold/fairlanes_battlefield_rigs/rigs.ozz
```

Run the Manyfold consumer build and incremental lifecycle checks against the
sibling checkout.

```sh
ruby ../manyfold/examples/acceptance/check-build.rb ../manyfold
```

Build and install the Android debug APK from the Linux host.

```sh
FAIRLANES_MANYFOLD_SOURCE_DIR="$(realpath ../manyfold)" bash android/build-apk.sh
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
adb shell monkey -p org.fairlanes.mobile 1
```

Check Flame Wave, model and texture alignment, attached equipment, and the
shared battlefield and inspection pose on both clients. Include a defeated
actor in inspection. The existing animation tests cover bind poses, masks and
layers, markers, interruption, pause and playback rate, and fractional sampling.
