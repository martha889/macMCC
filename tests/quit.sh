#!/bin/bash
# How long the game takes to quit: starts it, closes its window after $1 seconds (30), and times it until the process is gone.
cd "$(dirname "$0")/.."; W64_CLOSE=${1:-30} ./run-mcc.sh 75 > build/quit.txt 2>&1 & for i in $(seq 700); do grep -aq 'test close' build/run.log 2>/dev/null && [ "$i" -gt 20 ] && break; sleep .1; done
p=$(pgrep -f '^build/mcc/mcc.app/Contents/MacOS/mcc' | head -1); a=$(python3 -c 'import time;print(time.time())'); [ -n "$p" ] && sample "$p" 6 5 -file build/quit-sample.txt >/dev/null 2>&1 & 
p=$(pgrep -f '^build/mcc/mcc.app/Contents/MacOS/mcc' | head -1); a=$(python3 -c 'import time;print(time.time())'); while kill -0 "$p" 2>/dev/null; do sleep .05; done; python3 -c "import time;print('quit took %.1f s' % (time.time()-$a))"; wait; tail -1 build/quit.txt
