#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
image=fairlanes-android:local
docker build --platform linux/amd64 -t "$image" -f android/Dockerfile android
mkdir -p "$HOME/.cache/fairlanes-gradle"
docker run --rm --platform linux/amd64 \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp -e GRADLE_USER_HOME=/gradle \
  -v "$HOME/.cache/fairlanes-gradle:/gradle" \
  -v "$PWD:/workspace" \
  "$image" bash android/build-apk.sh
