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
LOG=build/play.log W64_HTTP=1 exec ./run-mcc.sh
