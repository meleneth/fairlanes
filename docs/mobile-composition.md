# Mobile component composition

Edit `scripts/mobile_layouts.rb` to remix the combat components. A layout has a
single row or column root; children have minimum sizes and flex weights.
Each required component appears exactly once per composition. The compiler
rejects duplicate/missing/unknown components, empty containers and invalid sizes.

Regenerate:
```sh
ruby scripts/mobile_layout_codegen.rb src/mobile/generated/combat_layout.hpp
```

The deterministic checked-in header enables pre-generated builds without Ruby.
When a Ruby runner is available, CMake checks the generated header before
building the SDL client or tests. The compiler is not shipped in the APK.

The generated functions resolve component regions using the shared track
allocator. C++ resolves repeated party tabs and combatant cards within those
regions. Rendering and hit-testing use the same CombatComposition.
