#!/usr/bin/env bash
set -euo pipefail

./build_emscripten_deploy_dir.sh

rsync -av --delete --exclude='/mobile/' dist/fairlanes/ whirred.io:dist/fairlanes/

ssh whirred.io '
  set -euo pipefail
  cd dist/fairlanes
  docker build -t fairlanes-staging .
  cd /www/docker-stuff
  docker compose up -d --no-deps fairlanes-staging
'
