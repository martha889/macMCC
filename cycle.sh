#!/bin/bash
# One round of work: test the runtime and rebuild the game side by side, then try.sh. The game is not run when either fails.
cd "$(dirname "$0")"; (DAISY_CACHE=$PWD/build/t/cache tests/run.sh) & t=$!
./build-mcc.sh >/dev/null; b=$?; wait $t || { echo "tests failed"; exit 1; }
[ $b = 0 ] || { tail -15 build/mcc.log; exit 1; }; ./finish-app.sh 2>&1 | tail -1
exec ./try.sh "$@"
