#!/bin/bash
# While you play: once Halo 3 has started, records one frame every 40 seconds, six times, into build/frames/1..6 (pictures of the game only).
cd "$(dirname "$0")"; up() { pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null; }
for i in $(seq 7200); do up && grep -aq 'halo3.dll at' build/play.log && break; sleep 1; done; up || { echo "the game was not started"; exit 1; }
mkdir -p build/frames; for n in 1 2 3 4 5 6; do sleep 40; up || break; ./capture.sh || continue; rm -rf "build/frames/$n"; mkdir "build/frames/$n"; mv build/cap/*.raw build/cap/frame.txt "build/frames/$n/"; echo "saved $n: $(grep -c . "build/frames/$n/frame.txt") lines"; done
