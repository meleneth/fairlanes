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
