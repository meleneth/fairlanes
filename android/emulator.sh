#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
export ANDROID_HOME="${FAIRLANES_EMULATOR_SDK:-$HOME/.local/share/fairlanes/android-sdk}"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export ANDROID_AVD_HOME="${FAIRLANES_AVD_HOME:-$HOME/.local/share/fairlanes/avd}"
export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$PATH"
avd=fairlanes-api35
image='system-images;android-35;google_apis;x86_64'
port="${FAIRLANES_EMULATOR_PORT:-5556}"
serial="emulator-$port"
action="${1:-start}"
case "$action" in setup|start|stop|status) ;; *) echo "Usage: $0 [setup|start|stop|status]" >&2; exit 2;; esac
if [[ "$action" == setup || "$action" == start ]]; then
  [[ "$(uname -m)" == x86_64 ]] || { echo "This emulator configuration requires an x86-64 Linux host." >&2; exit 1; }
  mkdir -p "$ANDROID_HOME/cmdline-tools" "$ANDROID_AVD_HOME"
  if [[ ! -x "$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" ]]; then
    for tool in curl unzip java; do command -v "$tool" >/dev/null || { echo "Missing host dependency: $tool" >&2; exit 1; }; done
    tmp="$(mktemp -d)"
    trap 'rm -rf "$tmp"' EXIT
    curl -fsSL https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip -o "$tmp/tools.zip"
    unzip -q "$tmp/tools.zip" -d "$tmp"
    mv "$tmp/cmdline-tools" "$ANDROID_HOME/cmdline-tools/latest"
  fi
  if [[ ! -x "$ANDROID_HOME/emulator/emulator" || ! -f "$ANDROID_HOME/system-images/android-35/google_apis/x86_64/source.properties" || ! -x "$ANDROID_HOME/platform-tools/adb" ]]; then
    sdkmanager --licenses
    sdkmanager "platform-tools" "emulator" "$image"
  fi
  if [[ ! -f "$ANDROID_AVD_HOME/$avd.ini" ]]; then
    printf 'no\n' | avdmanager create avd --name "$avd" --package "$image"
  fi
fi
[[ "$action" != setup ]] || exit 0
adb="$ANDROID_HOME/platform-tools/adb"
if [[ "$action" == stop ]]; then "$adb" -s "$serial" emu kill; exit; fi
if [[ "$action" == status ]]; then "$adb" -s "$serial" shell getprop sys.boot_completed; exit; fi
[[ -r /dev/kvm && -w /dev/kvm ]] || { echo "KVM unavailable: check /dev/kvm permissions and virtualization." >&2; exit 1; }
if ! "$adb" -s "$serial" emu avd name 2>/dev/null | grep -Fxq "$avd"; then
  if "$adb" devices | grep -q "^$serial[[:space:]]"; then
    echo "$serial already occupied by another emulator." >&2; exit 1
  fi
  args=(-avd "$avd" -port "$port" -accel on -gpu auto -no-snapshot-load -no-snapshot-save -no-audio)
  if [[ "${FAIRLANES_EMULATOR_HEADLESS:-0}" == 1 ]]; then args+=(-no-window -gpu swiftshader_indirect); fi
  nohup "$ANDROID_HOME/emulator/emulator" "${args[@]}" >"$ANDROID_AVD_HOME/$avd.log" 2>&1 </dev/null &
fi
deadline=$((SECONDS + 240))
until [[ "$("$adb" -s "$serial" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r' || true)" == 1 ]]; do
  if (( SECONDS >= deadline )); then echo "Emulator boot timed out; see $ANDROID_AVD_HOME/$avd.log" >&2; exit 1; fi
  sleep 2
done
echo "$serial ready"
