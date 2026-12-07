# Battlefield asset compilation

Fairlanes selects a battlefield closure from three Git repositories pinned
in [Manyfoldfile.lock](../Manyfoldfile.lock).

- Chibi carries modular humanoid meshes, character PNGs, the humanoid rig,
  equipment sockets, and base clips. [Chibi package](https://github.com/meleneth/manyfold-chibi-fantasy)
- Creatures carries composite models, creature-specific meshes and PNGs, rig
  definitions, attachments, and visual clips. It declares chibi as a
  dependency for shared anatomy and equipment. The lock resolves chibi once
  for both paths. [Creature package](https://github.com/meleneth/manyfold-fantasy-creatures)
- Environments carries six authored props and the moss/soil material.
  [Environment package](https://github.com/meleneth/manyfold-fantasy-environments)

The local asset set combines those packages with Fairlanes' effects and
materials. The battlefield declaration maps monster kinds to imported visuals
and owns combat action routing, hero-only clip additions, arena placement, and
formations. The animation and preview tools retain the existing mesh, texture,
and rig keys. [Local asset set](../assets/mobile/asset.rb),
[Battlefield declaration](../assets/mobile/battlefield.rb)

## Install the locked sources

From the Fairlanes root with a checkout of the pinned SDK:

```sh
ruby ../manyfold/ruby/bin/manyfold install
ruby ../manyfold/ruby/bin/manyfold list
ruby ../manyfold/ruby/bin/manyfold inspect model:creatures:wolf
```

Install is explicit. CMake and the authoring tools use the installed revisions
offline. GitLab provisions them before configuration. CPM reads the SDK
revision from `cmake/manyfold-revision.txt`. Use `CPM_manyfold_SOURCE` to
select an SDK checkout in CMake. Android Gradle forwards
`FAIRLANES_MANYFOLD_SOURCE_DIR` to that cache option. Standalone Ruby asset
tools use the same environment variable and default to a sibling SDK checkout.

Install a live asset checkout for local editing with
`ruby ../manyfold/ruby/bin/manyfold override creatures ../manyfold-fantasy-creatures`.
Clear it by running the same command with the alias alone. Use
`-DMANYFOLD_REPRODUCIBLE=ON` for reproducible CMake configuration. The asset
DSL executes trusted Ruby code on the build host. Use the package READMEs,
license files, and provenance records to identify what you can publish or
redistribute.

## Cooked outputs

| Responsibility | Implementation |
| --- | --- |
| Typed asset closure and path resolution | Manyfold repositories and graph |
| Triangulated OBJ parsing and UV/normal reads | `Manyfold::MeshCompiler` |
| Skeletons, clips, transforms, and deterministic rig definitions | `Manyfold::Animation` and `Manyfold::RigWriter` |
| PNG decoding, atlas packing, padding, dilation, and UV regions | `Manyfold::Atlas` and `manyfold_add_atlas` |
| Native Ozz compiler and byte decoding | `manyfold_add_animation_archive` and `manyfold::decode_rig_archive` |
| Conversion of atlas and material PNGs to RGBA8 | `scripts/cook_texture_rgba8.rb` |
| Embedding RGBA8 textures, the rig archive, and SPIR-V as ELF objects | `manyfold_embed` |
| Reusable model composition and visual animation | Manyfold artwork packages |
| Monster model and combat action mapping, layer indexes, and playback | Fairlanes |

The atlas preserves the existing keys, padding, and `effects/` exclusion
from RGB dilation. The client embeds each texture as two little-endian
32-bit dimensions followed by tightly packed RGBA8 pixels. The rig archive
stays at version 1. Linux shares the Ozz targets between the cooker and
runtime. Android links the target runtime and invokes the Linux host cooker.

CMake tracks the lock, overrides, declaration inventories, and artwork in
all participating roots. Atlas and material targets depend on their resolved
PNG inputs. A mesh edit rebuilds model content without recooking the atlas.
Moving a source between packages requires rebuilding the affected producers
after installing the new lock.

## Focused verification

```sh
ruby scripts/test_battlefield_asset_repositories.rb
ruby scripts/test_battlefield_animation_dsl.rb
ruby scripts/test_battlefield_atlas.rb
scripts/check_texture_coverage
```

The migration test compares evaluated models, attachment transforms, geometry,
texture bytes, formations, generated rigs, and combat action routing with the
pre-extraction baseline. Update the digests when making intentional asset or
mapping changes. The action coverage and texture-preview tests check
individual mappings and UV-masked components.

## Minimal independent consumer

In a new directory, create these files. This example cooks a mesh, a texture,
and a local asset set. Its executable consumes the embedded bundle through
the standard Manyfold runtime.

```ruby
# Manyfoldfile
source :chibi, git: "https://github.com/meleneth/manyfold-chibi-fantasy.git", ref: "main"
source :environments, git: "https://github.com/meleneth/manyfold-fantasy-environments.git", ref: "main"
source :local, path: "assets"
select "local:starter"
```

```ruby
# assets/asset.rb
asset_set :starter, includes: ["mesh:chibi:sword", "texture:environments:materials/ground"]
```

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.24)
project(Starter LANGUAGES CXX)
add_subdirectory("${MANYFOLD_SDK}" manyfold-sdk)
manyfold_add_library(TARGET starter_assets MANIFEST Manyfoldfile)
add_executable(starter main.cpp)
target_link_libraries(starter PRIVATE starter_assets)
get_target_property(bundle starter_assets MANYFOLD_BUNDLE)
manyfold_embed(TARGET starter INPUT "${bundle}" NAME starter_bytes PRODUCER starter_assets_cook)
```

```cpp
// main.cpp
#include "starter_assets/index.hpp"
#include "starter_bytes.hpp"

int main() {
    namespace generated = manyfold::generated::starter_assets;
    manyfold::Bundle bundle(std::as_bytes(std::span(starter_bytes)),
                            generated::index, generated::manifest);
    return bundle.resolve(generated::mesh::package_chibi_fantasy::id_sword).bytes().empty();
}
```

```sh
ruby "$MANYFOLD_SDK/ruby/bin/manyfold" install
cmake -S . -B build -G Ninja -DMANYFOLD_SDK="$MANYFOLD_SDK"
cmake --build build
./build/starter
```
