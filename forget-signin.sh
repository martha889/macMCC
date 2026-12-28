#!/bin/bash
# Removes the Xbox sign-in that play.sh keeps in this Mac's Keychain. The next start asks you to sign in again.
S="Halo MCC Xbox sign-in"; pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null && { echo "Close the game first, or it would save the sign-in again."; exit 1; }
security find-generic-password -s "$S" >/dev/null 2>&1 || { echo "No sign-in is saved."; exit 0; }
security delete-generic-password -s "$S" >/dev/null && echo "The saved sign-in is gone."
