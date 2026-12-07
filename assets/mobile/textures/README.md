# Modular UV painting

Run from the repository root:

```sh
ruby scripts/battlefield_uv_templates.rb ../manyfold-fantasy-creatures/assets/meshes build/uv-templates
```

The SVGs use the renderer's convention: U increases right, V increases down.
Open the matching SVG as a guide layer, paint on another layer, and export an
individual 8-bit non-interlaced PNG (without the guide). Keep the source PNG
under the owning package's texture tree. The
[chibi package](https://github.com/meleneth/manyfold-chibi-fantasy) owns the
character PNGs. Creature textures and their original provenance records live in
the [creature package](https://github.com/meleneth/manyfold-fantasy-creatures).
Install a local override to edit or normalize imported maps
from the Fairlanes tools. The atlas is a build artifact.

Ruby part declarations accept an explicit texture: "characters/parts/head"
key (without the PNG extension). Geometry and texture can be reused
independently. Each registered monster part uses a source OBJ and an explicit
64×64 RGBA PNG under its creature's component directory. A palette variant
can compose its base with `include_model` and override textures and tints by
component. Use separate maps for left and
right meshes with different UVs. Never add a Flame Wave texture.

## Interactive Blender preview

Install the host-only Ruby picker dependency once:

```sh
gem install tty-prompt -v '~> 0.23'
scripts/preview_texture
```

Use arrow keys and Enter; type to filter live. The category and advanced
filter menu entries narrow large inventories. Advanced filters support
`mesh:head model:wolf part:ear !skin` (AND matching, ! exclusion).
The selected mesh/texture identity is saved per checkout under XDG_STATE_HOME
(default ~/.local/state), restored on startup, and selected again after Blender
closes. Ctrl-C exits. The chooser evaluates the DSL, including instances;
legacy implicit fallbacks are excluded. `--list` needs no gem.
Set BLENDER to override the executable. The preview Python script disables
the splash through Blender preferences, not the unsupported --no-splash flag.

## Complete models

Choose [Complete models] in the texture workbench, then type a monster name
or navigate with the arrow keys. Each DSL part is a separate named Blender
object parented to a common root. Preview uses the static authored pose,
not combat animation or entity-specific equipment. The chibi entry is the
base model with its declared parts, not a generated equipment loadout.
Toggle tint to compare raw textures against authored colors.

Direct commands (no TUI gem needed):

```sh
scripts/preview_texture --list-models
scripts/preview_texture --model monster/grass_wolf
scripts/preview_texture --model monster/grass_wolf --raw
```

## Source coverage invariant

Explicit ordinary mesh textures must have opaque painted texels inside the
union of their UV triangles (pixel-center coverage) and RGBA zero outside.
Run `scripts/check_texture_coverage` to check, or `scripts/check_texture_coverage --normalize`
to clear unused source texels. This command never updates AI provenance hashes;
normalization is not human review. Effects and legacy implicit maps are excluded.
Atlas compilation dilates RGB into transparent texels without altering source PNGs.

Mobile battlefield decals sample the source maps under `effects/` on their
existing animated geometry. Their alpha controls the cutout in the fragment
shader. Shield and haste use their status-specific maps. Hitpoint numbers
remain text and Flame Wave uses its existing procedural geometry.

Record new AI-assisted source maps in `ai-provenance.json` using their initial
Git blob SHA-1 and leave `human_reviewed` false until a human reviews them.
