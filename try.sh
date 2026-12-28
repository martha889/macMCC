#!/bin/bash
# Runs the built game for $1 seconds; shows the log after Steam starts and leaves a picture of every SHOT_AT-th frame in
# build/shots. W64_KEYS="secs:code ..." presses keys (36 return, 53 escape, 123-126 left right down up).
cd "$(dirname "$0")"; mkdir -p build/shots; rm -f build/shots/*.raw build/shots/*.png
W64_SHOT=$PWD/build/shots/%d.raw W64_SHOT_AT=${SHOT_AT:-300} SAMPLE=1 ./run-mcc.sh "${1:-40}"; [ $? = 75 ] && exit 75; sed -n '/SteamID:/,$p' build/run.log | grep -vE 'Steam ID:|no code for|0x406d1388|CELL_SPI' | cut -c1-260 | head -"${2:-90}"
for f in build/shots/*.raw; do [ -f "$f" ] && python3 tools/shot.py "$f" "${f%.raw}.png" >/dev/null; done; rm -f build/shots/*.raw; ls build/shots | sort -n | tr '\n' ' '
