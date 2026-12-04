# Modular UV painting

Run from the repository root:

```sh
ruby scripts/battlefield_uv_templates.rb assets/mobile/meshes build/uv-templates
```

The SVGs use the renderer's convention: U increases right, V increases down.
Open the matching SVG as a guide layer, paint on another layer, and export an
individual 8-bit non-interlaced PNG (without the guide). Keep the source PNG
under assets/mobile/textures; the atlas is a build artifact.

Ruby part declarations accept an explicit texture: "characters/parts/head"
key (without the PNG extension). Geometry and texture can be reused
independently. During migration, parts without a key use existing materials
or the previous combatant textures. Never add a Flame Wave texture.

## Interactive Blender preview

From the repository root, run `scripts/preview_texture`. Select a number or
filter by mesh, texture, model or part name. The chooser evaluates the Ruby
scene DSL and lists unique explicit OBJ/PNG associations (including instances).
Legacy implicit material fallbacks are deliberately excluded. Use
`scripts/preview_texture --list` for a non-interactive inventory, or set
`BLENDER=/path/to/blender` to choose a different executable. No additional Ruby
gems are required. Blender opens in a fresh scene with its splash disabled.
