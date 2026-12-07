#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
mkdir -p vendor
sdl_tag=release-3.4.22
if [[ ! -d vendor/SDL/.git ]]; then
  git clone --depth 1 --branch "$sdl_tag" https://github.com/libsdl-org/SDL.git vendor/SDL
elif [[ "$(git -C vendor/SDL describe --tags --exact-match HEAD 2>/dev/null || true)" != "$sdl_tag" ]]; then
  # Restore only our previously patched upstream file; preserve unrelated edits.
  git -C vendor/SDL restore -- android-project/app/src/main/java/org/libsdl/app/SDLSurface.java
  git -C vendor/SDL fetch --depth 1 origin "refs/tags/$sdl_tag:refs/tags/$sdl_tag"
  git -C vendor/SDL checkout --detach "$sdl_tag"
fi
[[ "$(git -C vendor/SDL describe --tags --exact-match HEAD)" == "$sdl_tag" ]]
# SDL includes the optional edge-back gesture strips in its safe rectangle.
# They are not display occlusions: taps and rendering remain available there.
# Keep system bars, mandatory gestures, tappable-element insets and cutouts.
# Apply the narrow, idempotent change to the pinned upstream Java source.
surface=vendor/SDL/android-project/app/src/main/java/org/libsdl/app/SDLSurface.java
gesture_line='                                               WindowInsets.Type.systemGestures() |'
if git -C vendor/SDL show HEAD:android-project/app/src/main/java/org/libsdl/app/SDLSurface.java | grep -Fxq "$gesture_line"; then
  sed -i '/^[[:space:]]*WindowInsets\.Type\.systemGestures() |$/d' "$surface"
else
  printf 'Unexpected SDL inset implementation; review the safe-area patch.\n' >&2
  exit 1
fi
# Provision locked assets before Gradle can configure CMake.
bash ../scripts/install-manyfold-assets.sh
# Use the upstream pinned SDL Gradle wrapper.
bash vendor/SDL/android-project/gradlew -p "$PWD" --no-daemon :app:assembleDebug
printf '\nAPK: %s/app/build/outputs/apk/debug/app-debug.apk\n' "$PWD"
