#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
image=fairlanes-android:local
docker build --platform linux/amd64 -t "$image" -f android/Dockerfile android
state="${XDG_DATA_HOME:-$HOME/.local/share}/fairlanes/android-build-home"
mkdir -p "$HOME/.cache/fairlanes-gradle" "$state/.android"
docker run --rm --platform linux/amd64 \
  --user "$(id -u):$(id -g)" \
  -e MANYFOLD_CACHE=/build-home/.cache/manyfold/v1 \
  -e HOME=/build-home -e ANDROID_USER_HOME=/build-home/.android -e GRADLE_USER_HOME=/gradle \
  -e JAVA_TOOL_OPTIONS=-Duser.home=/build-home \
  -e FAIRLANES_ANDROID_ABI="${FAIRLANES_ANDROID_ABI:-arm64-v8a}" \
  -v "$state:/build-home" \
  -v "$HOME/.cache/fairlanes-gradle:/gradle" \
  -v "$PWD:/workspace" \
  "$image" bash android/build-apk.sh
