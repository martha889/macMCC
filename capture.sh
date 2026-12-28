#!/bin/bash
# Saves one frame of the running game, step by step, in build/cap (pictures of the game only). Then: tools/rawpng.py build/cap/*.raw
cd "$(dirname "$0")"; pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null || { echo "The game is not running."; exit 1; }
n=$(grep -ac 'frame captured' build/play.log); rm -f build/cap/*.raw build/cap/*.png build/cap/frame.txt; touch build/cap/go
for i in $(seq 40); do [ "$(grep -ac 'frame captured' build/play.log)" -gt "$n" ] && { grep -a 'frame captured' build/play.log | tail -1; exit 0; }; sleep .5; done; rm -f build/cap/go; echo "no frame came"; exit 1
