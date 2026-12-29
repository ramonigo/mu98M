#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$ROOT"
test -f .runtime.env || { echo 'Run python3 configure-native.py first.'; exit 1; }
# Read literal KEY=VALUE without shell evaluation.
while IFS='=' read -r key value; do [ -z "$key" ] || export "$key=$value"; done < .runtime.env
pids=''
stop() { [ -z "$pids" ] || kill $pids 2>/dev/null || true; }
trap stop EXIT INT TERM
for service in ConnectServer JoinServer DataServer GameServer; do
  (cd "$ROOT/$service" && exec "./$service") >"$ROOT/$service/runtime.log" 2>&1 &
  pids="$pids $!"
  sleep 2
done
wait
