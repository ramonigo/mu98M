#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$ROOT"
test -f .env || { echo 'Run configure-web.py first.'; exit 1; }
node --env-file=.env editor/server.js >editor.log 2>&1 &
editor_pid=$!
trap 'kill "$editor_pid" 2>/dev/null || true' EXIT INT TERM
node --env-file=.env web/server.js
