#!/bin/bash
# Starts the converted game for playing (Steam must be running). What it reports goes to build/play.log (the one before: play-before.log); no address, password or sign-in key is written there.
cd "$(dirname "$0")"; pgrep -xq steam_osx || { echo "Start Steam first, then run this again."; exit 1; }
pgrep -f "update-when-closed.sh" >/dev/null && { echo "An update is being built or waiting for the game to close. Try again in about a minute."; exit 1; }
[ -x build/mcc/mcc.app/Contents/MacOS/mcc ] || { echo "Run ./build-mcc.sh and ./finish-app.sh first."; exit 1; }
# a game that was just quit goes on closing its connections for some seconds, out of sight
up() { pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null; }; if up && tail -c 20000 build/play.log 2>/dev/null | grep -aq "the program is ending"; then echo "The last game is still closing; starting in a moment."; for i in $(seq 40); do up || break; sleep .5; done; fi
up && { echo "The game is already running."; exit 1; }
[ -f build/play.log ] && mv build/play.log build/play-before.log
# keeps the Xbox sign-in in this Mac's Keychain under this name; ./forget-signin.sh removes it
export W64_KEYCHAIN="Halo MCC Xbox sign-in" PE2_INPUTLOG=1   # the log also gets where each click landed
mkdir -p build/cap; rm -f build/cap/go; export W64_CAPTURE="$PWD/build/cap"   # one frame is saved there when capture.sh asks (pictures of the game only)
# ./play.sh glow: records a frame by itself when something is far too bright (build/cap/glow1...; the game stops for a moment, at most 8 times)
# ./play.sh debug: also notes each file and Steam call (names only), and what the game waits for when it is stuck; ./play.sh oldwait: threads wait the old, slower way
[ -f build/peek ] && export W64_PEEK="$(grep -v '^#' build/peek | tr '\n' '|')" W64_PEEK_FILE="$PWD/build/crash-memory.bin" W64_PEEK_EVERY=5 W64_NEAR_LOG=halo4.dll+111a588   # what a crash report prints of the game's memory (seh.c)
for a in "$@"; do case "$a" in debug) export DAISY_STEAM_TRACE=1 W64_FTRACE=1 W64_HANGLOG=1;; oldwait) export W64_WAKEALL=1;; glow) rm -rf build/cap/glow[0-9]*; export W64_GLOW=0.15;; *) echo "unknown option: $a"; exit 1;; esac; done
echo "Starting; the window comes up in a few seconds."
# Steam can be half closed: its process is still there, but it answers no program. The game then waits up to 90 s without a window.
( for i in $(seq 40); do sleep 1; grep -aq "Steam for Mac is ready" build/play.log 2>/dev/null && exit; [ $i -ge 12 ] && grep -aq "Steam for Mac is not running" build/play.log 2>/dev/null && { echo "Steam is open but doesn't answer. Force quit the game and Steam, open Steam again, wait until it is signed in, then run this again."; exit; }; done ) &
LOG=build/play.log W64_HTTP=1 exec ./run-mcc.sh
