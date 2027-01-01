#!/bin/bash
# Saves one frame of the running game ("./capture.sh all": measures every draw too; the game stands still for half a minute), step by step, in build/cap (pictures of the game only). Then: tools/rawpng.py build/cap/*.raw
cd "$(dirname "$0")"; pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null || { echo "The game is not running."; exit 1; }
# ./capture.sh all 10: waits 10 s first, time to go back to the game and look at the right place
if [ "${2:-0}" -gt 0 ] 2>/dev/null; then echo "Go back to the game. The recording starts in $2 seconds."; sleep "$2"; fi
n=$(grep -ac 'frame captured' build/play.log); rm -f build/cap/*.raw build/cap/*.png build/cap/frame.txt; [ "${1:-}" = all ] && echo all > build/cap/go || touch build/cap/go
for i in $(seq 180); do [ "$(grep -ac 'frame captured' build/play.log)" -gt "$n" ] && { grep -a 'frame captured' build/play.log | tail -1; exit 0; }; sleep .5; done; rm -f build/cap/go; echo "no frame came"; exit 1
