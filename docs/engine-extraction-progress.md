# Engine extraction checkpoint

The latest extraction checkpoint is the commit containing this page
(`git log -1 --format=%H -- docs/engine-extraction-progress.md`).
Source cleanup is `df47fd2`, target separation is `af690ae`, and the headless
option is `d9ba9c7`. The local checkout already contained untracked `android/`
material, which is outside this task.

Slices 1 through 4 are implemented. Engine and regression sources have no
known terminal edges. Terminal-only tests live under `tests/widgets`, and
generated content tests use a native build context. The guard scans both
checked-in production files and generated simulation code.

Verification so far includes Ruby syntax, Git whitespace, the source guard,
and configuration of `/tmp/fairlanes-headless` in Debug with
`FAIRLANES_BUILD_TUI=OFF` and an invalid FTXUI source override. Initial
configuration failed on CPM DNS. The successful retry used the desktop
CPM cache and locally cached EnTT, SML, and Tracy sources. The desktop build
compiled all desktop units without warnings before test separation, but link
failed because CMake deduplicated the repeated archive list. The linker fix
uses the generic RESCAN capability where available and models the static
cycle explicitly as a fallback.

Next, build and test both configurations, fix any missing direct includes,
verify the engine with PCH off, and compare production regression recordings.
Verify the graph, commands, build outputs, and interactive desktop, then
replace this checkpoint with permanent documentation.
