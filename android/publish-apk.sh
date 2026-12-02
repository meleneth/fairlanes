#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

host=whirred.io
url=https://whirred.io/fairlanes-staging/mobile/fairlanes.apk
apk=android/app/build/outputs/apk/debug/app-debug.apk

# Independent mobile deployment: never build or deploy the WASM frontend.
ssh "$host" 'set -euo pipefail
  test -f dist/fairlanes/Dockerfile
  test -f dist/fairlanes/index.html
  cd /www/docker-stuff
  docker compose config --services | grep -Fx fairlanes-staging >/dev/null
'

FAIRLANES_ANDROID_ABI=arm64-v8a bash android/build-in-docker.sh
[[ -s "$apk" ]]
entries=$(unzip -Z1 "$apk")
grep -Fx 'lib/arm64-v8a/libmain.so' <<< "$entries" >/dev/null
if grep -E '^lib/x86_64/' <<< "$entries" >/dev/null; then
  echo "Refusing to publish an emulator APK" >&2; exit 1
fi
expected=$(sha256sum "$apk" | cut -d ' ' -f 1)
remote_tmp=$(ssh "$host" 'mkdir -p dist/fairlanes/mobile; mktemp -d "$HOME/dist/.fairlanes-apk.XXXXXXXX"')
[[ "$remote_tmp" =~ ^/[a-zA-Z0-9_./-]+/dist/\.fairlanes-apk\.[a-zA-Z0-9]+$ ]]
cleanup() { ssh "$host" rm -rf -- "$remote_tmp" || true; }
trap cleanup EXIT
scp "$apk" "$host:$remote_tmp/fairlanes.apk"
scp webserve/nginx.conf "$host:$remote_tmp/nginx.conf"

ssh "$host" bash -s -- "$remote_tmp" "$expected" <<'REMOTE'
set -euo pipefail
staging="$1"
expected="$2"
printf '%s  %s\n' "$expected" "$staging/fairlanes.apk" | sha256sum -c -
cd dist/fairlanes
chmod 0644 "$staging/fairlanes.apk" "$staging/nginx.conf"
mv -f -- "$staging/fairlanes.apk" mobile/fairlanes.apk
mv -f -- "$staging/nginx.conf" nginx.conf
docker build -t fairlanes-staging .
cd /www/docker-stuff
docker compose up -d --no-deps --force-recreate fairlanes-staging
REMOTE

actual=$(curl --fail --silent --show-error --location --retry 2 \
  -H 'Cache-Control: no-cache' "$url?sha=$expected" | sha256sum | cut -d ' ' -f 1)
[[ "$expected" == "$actual" ]] || {
  echo "Public APK checksum mismatch; check routing and cache." >&2
  exit 1
}
printf '\nPublished and verified: %s\nSHA256: %s\n' "$url" "$expected"
