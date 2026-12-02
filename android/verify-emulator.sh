#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
export FAIRLANES_ANDROID_ABI=x86_64
export ANDROID_HOME="${FAIRLANES_EMULATOR_SDK:-$HOME/.local/share/fairlanes/android-sdk}"
serial="emulator-${FAIRLANES_EMULATOR_PORT:-5556}"
package=org.fairlanes.mobile
output=android/app/build/outputs/apk/debug/app-debug.apk
mkdir -p android/verification
bash android/emulator.sh start
bash android/build-in-docker.sh
adb=("$ANDROID_HOME/platform-tools/adb" -s "$serial")
"${adb[@]}" install -r "$output"
"${adb[@]}" shell am force-stop "$package"
"${adb[@]}" logcat -c
"${adb[@]}" shell am start -W -n "$package/org.libsdl.app.SDLActivity" | tee android/verification/launch.txt
sleep 10
"${adb[@]}" logcat -d -v threadtime > android/verification/logcat.txt
"${adb[@]}" exec-out screencap -p > android/verification/screenshot.png
"${adb[@]}" shell pidof "$package" >/dev/null
if grep -E 'FATAL EXCEPTION|Fatal signal|Fairlanes:|SDL_Init:|Create window:' android/verification/logcat.txt; then
  echo "Potential startup failure; inspect android/verification/logcat.txt" >&2
  exit 1
fi
echo "Startup smoke test passed; inspect android/verification/screenshot.png and logcat.txt"
