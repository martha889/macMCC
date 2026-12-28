#!/bin/bash
# Waits (up to 9 hours) for the game to be closed, then rebuilds it and checks for 15 seconds that it starts.
cd "$(dirname "$0")"; for i in $(seq 10800); do pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null || break; sleep 3; done
sleep 2; ./build-mcc.sh | grep -iE ' error|error:|running'; [ "${PIPESTATUS[0]}" = 0 ] || { echo "build failed"; exit 1; }
./finish-app.sh 2>/dev/null | tail -1; ./run-mcc.sh 15 2>/dev/null | tail -1
grep -nE 'halo3.dll at|UNHANDLED|w64: fault|not lifted|frames presented' build/run.log | cut -c1-160
