#!/usr/bin/env bash
# Runs the uptimed core and forwards each state-change event to the insight service.
# Usage: scripts/run.sh [config-file]     (config path is relative to core/)
set -uo pipefail

INSIGHT_URL="${INSIGHT_URL:-http://localhost:8080/api/events}"
CONFIG="${1:-config.json}"

cd "$(dirname "$0")/../core"

./build/uptimed "$CONFIG" | while IFS= read -r line; do
  curl -fsS -X POST "$INSIGHT_URL" -H 'Content-Type: application/json' -d "$line" > /dev/null \
    || echo "warning: could not deliver event to $INSIGHT_URL" >&2
done
