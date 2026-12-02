# Building and embedding the simulation engine

Link a frontend or application against `Fairlanes::Engine`. This interface
supplies the `fl` composition archive, `fl_core` simulation systems,
`fl_skills`, `fl_monsters`, and the `sr` Seerin runtime. It preserves
archive rescanning for cross-references between the gameplay libraries.

The desktop executable links `fl_widgets` for FTXUI widgets, the generated
FTXer composition, desktop and attract sessions, and the web screen bridge.
Both desktop replay and the standalone `fairlanes_regression` executable link
`fl_regression` for recording and regression instrumentation. Both consumer
libraries depend on `Fairlanes::Engine`.

```text
fairlanes ────────────► fl_widgets ──────────────┐
     └─► fl_regression ◄── fairlanes_regression  │
                └─────────────┬─────────────────┘
                              ▼
                       Fairlanes::Engine
                              │
                              ▼
                             sr
```

## Composition and lifetime

Only executable composition roots and the world owner's own implementation may
name `GrandCentral`. Desktop and regression bootstrap code construct the world
and inject scoped contexts and explicit operations such as advancing one beat.
The mandatory `fairlanes_architecture_check` also checks generated production
sources and rejects terminal dependencies in engine and regression source.
Tests can construct their world at the fixture composition boundary.

Keep the world alive until its consumers and their subscriptions have been
destroyed. Contexts borrow stable storage. The world owns accounts, accounts
own parties and characters in deques, and native combat logs have stable
pointee addresses. Keep UI adapters and regression observers within those
lifetimes. The desktop session controls wall-clock pacing and input. It uses
the injected frame mutex and beat operation to coordinate the shared state.
The engine, including Seerin, advances logical time independently of pacing.

## Desktop

```sh
cmake -S . -B build-linux-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
scripts/build
scripts/build --test
build-linux-debug/fairlanes
```

FTXUI is enabled by default. The checked-in FTXer composition builds with the
desktop frontend. Maintainers with the sibling Ruby tools can check it through
the `fairlanes_ftxer_ui_check` target.

## Headless

Use a fresh directory to inspect isolation without artifacts from an older build.

```sh
cmake -S . -B build-headless -G Ninja \
  -DFAIRLANES_BUILD_TUI=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-headless
ctest --test-dir build-headless --output-on-failure
build-headless/fairlanes_regression --fixture woodland_mouse_duel --seed 42 \
  --beat-cap 1200 --record /tmp/woodland_mouse_duel.json --assert-expected
```

The headless configuration builds the native simulation tests, including
Ruby-generated content coverage. For a direct-include check, configure a
separate tree with `-DFAIRLANES_ENABLE_ENGINE_PCH=OFF` and build
`fairlanes_regression`. The Ruby or pregenerated content prerequisites apply
to both configurations.

To verify that FTXUI acquisition is unreachable, add
`-DFETCHCONTENT_SOURCE_DIR_FTXUI=/nonexistent/ftxui` when configuring the fresh
tree. CMake may report that the override was unused. Inspect the tree,
`compile_commands.json`, and the graph, commands, and targets below for
FTXUI, FTXer, `fl_widgets`, and desktop lifecycle entries. Expect none.

```sh
cmake -S . -B build-headless --graphviz=build-headless/targets.dot
ninja -C build-headless -t targets all
ninja -C build-headless -t commands fairlanes_regression fairlanes_tests
find build-headless \( -iname '*ftxui*' -o -iname '*ftxer*' \)
```

The desktop `--no-ui` flag is a paced mode of the desktop executable. Use the
headless build and standalone regression runner for terminal-free execution.
See [combat regression](../combat-regression.md) for seed sets, fixture
variants, and playback of headless recordings in the desktop client.
