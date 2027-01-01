#!/bin/bash
# Runs the converted game for at most $1 seconds (default: until it quits); output goes to build/run.log, or $LOG.
cd "$(dirname "$0")"; L=${LOG:-build/run.log}
pgrep -f "$PWD/build/mcc/mcc.app/Contents/MacOS/mcc|^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null && { echo "The game is already running (a test, or you playing). Try again when it has closed."; exit 75; }
python3 -I tools/depots.py game/mcc build/mcc/data build/mcc/data/MCC/Binaries/Win64/steam_depots.txt > build/depots.log 2>&1   # which Halo games are fully here
export W64_ROOT=$PWD/build/mcc/data W64_LEARN_DIR=$PWD/build/mcc/learn W64_MISSING=1 W64_EXC=1
export W64_NEAR=halo4.dll,haloreach.dll,groundhog.dll   # these games keep addresses in 32 bits: their memory must lie close together
DYLD_INSERT_LIBRARIES=$PWD/build/abtrace.dylib build/mcc/mcc.app/Contents/MacOS/mcc > "$L" 2>&1 & p=$!
if [ -n "${1:-}" ]; then for i in $(seq "$1"); do kill -0 $p 2>/dev/null || break; sleep 1; done; [ -n "${SAMPLE:-}" ] && kill -0 $p 2>/dev/null && { sample $p 2 -file build/sample.txt >/dev/null 2>&1 & q=$!; for i in $(seq 25); do kill -0 $q 2>/dev/null || break; sleep 1; done; kill $q 2>/dev/null; }; kill -0 $p 2>/dev/null && { echo "still running after $1 s: stopped"; kill $p; sleep 1; kill -9 $p 2>/dev/null; }; fi
wait $p; echo "exit $?"
pkill -f "$PWD/build/mcc/mcc.app/Contents/" 2>/dev/null; true   # the shader helper of this run
