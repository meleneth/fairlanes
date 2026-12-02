#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
mkdir -p vendor
if [[ ! -d vendor/SDL/.git ]]; then
  git clone --depth 1 --branch release-3.2.16 https://github.com/libsdl-org/SDL.git vendor/SDL
fi
[[ "$(git -C vendor/SDL describe --tags --exact-match HEAD)" == release-3.2.16 ]]
# Use the upstream pinned SDL Gradle wrapper.
bash vendor/SDL/android-project/gradlew -p "$PWD" --no-daemon :app:assembleDebug
printf '\nAPK: %s/app/build/outputs/apk/debug/app-debug.apk\n' "$PWD"
