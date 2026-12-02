#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
mkdir -p vendor
if [[ ! -d vendor/SDL/.git ]]; then
  git clone --depth 1 --branch release-3.2.16 https://github.com/libsdl-org/SDL.git vendor/SDL
fi
[[ "$(git -C vendor/SDL describe --tags --exact-match HEAD)" == release-3.2.16 ]]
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
# Use the upstream pinned SDL Gradle wrapper.
bash vendor/SDL/android-project/gradlew -p "$PWD" --no-daemon :app:assembleDebug
printf '\nAPK: %s/app/build/outputs/apk/debug/app-debug.apk\n' "$PWD"
