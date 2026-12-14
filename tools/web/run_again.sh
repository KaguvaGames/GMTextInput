#!/bin/bash
# Runs a plan on the site that run_web.sh built last.   QUERY='?page=0' PLAN=tools/web/plan_ime.json bash tools/web/run_again.sh
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="${1:-$LOCALAPPDATA/Temp/gmx_gmtextinput_web}"
PORT=$((20000 + RANDOM % 20000))
python "$ROOT/../GameNetworkingSockets/tools/html5_check/serve.py" "$WORK/site" $PORT > "$WORK/serve.log" 2>&1 &
SERVER=$!
sleep 1
RUN="$WORK/run_$(date +%H%M%S)"
node "$ROOT/tools/web/ti_cdp.mjs" "http://127.0.0.1:$PORT/index.html${QUERY-?autotest=1}" "$RUN" "${PLAN:-$ROOT/tools/web/plan_autotest.json}"
kill $SERVER 2>/dev/null
echo "$RUN"
grep -E "TI: |watch|\[exception\]|\[timeout\]|\[eval\]|\[warning\]|Unhandled|\[cdp-error\]" "$RUN/console.txt"
