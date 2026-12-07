#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
revision="$(<"$root/cmake/manyfold-revision.txt")"
[[ "$revision" =~ ^[0-9a-f]{40}$ ]] || { echo "Invalid Manyfold SDK revision" >&2; exit 1; }
if [[ -n "${FAIRLANES_MANYFOLD_SOURCE_DIR:-}" ]]; then
  sdk="$(cd "$root/android" && cd "$FAIRLANES_MANYFOLD_SOURCE_DIR" && pwd)"
else
  cache="${XDG_CACHE_HOME:-$HOME/.cache}/fairlanes/manyfold-sdk"
  mkdir -p "$cache"
  sdk="$cache/$revision"
  if [[ ! -f "$sdk/ruby/bin/manyfold" ]]; then
    tmp="$(mktemp -d "$cache/.checkout.XXXXXXXX")"
    trap 'rm -rf "$tmp"' EXIT
    git -C "$tmp" init --quiet
    git -C "$tmp" fetch --quiet --depth 1 https://github.com/meleneth/manyfold.git "$revision"
    git -C "$tmp" checkout --quiet --detach FETCH_HEAD
    [[ "$(git -C "$tmp" rev-parse HEAD)" == "$revision" ]]
    mv -T "$tmp" "$sdk" || [[ -f "$sdk/ruby/bin/manyfold" ]]
  fi
  [[ "$(git -C "$sdk" rev-parse HEAD)" == "$revision" ]]
fi
ruby "$sdk/ruby/bin/manyfold" --manifest "$root/Manyfoldfile" install
