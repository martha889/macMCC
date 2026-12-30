#!/bin/bash
# Downloads more of the collection's games (Windows, app 976730) from your own Steam account into game/mcc, beside what is there.
#   ./fetch-games.sh odst reach        or: halo1 halo2 h2a halo4 all
# Safe to run again: finished files are checked and kept. Sign-in is by QR code in the Steam mobile app; no login is saved.
set -euo pipefail
cd "$(dirname "$0")"; use="Usage: $0 odst|reach|halo4|halo2|h2a|halo1|all ...
  odst 10 GB   reach 19 GB   halo4 49 GB   halo2 53 GB   h2a 9 GB (Halo 2 Anniversary multiplayer)   halo1 16 GB"
[ $# -gt 0 ] || { echo "$use"; exit 1; }
[ -d game/mcc ] || { echo "Run ./fetch-halo3.sh first: it brings the files that all the games share."; exit 1; }
pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null && { echo "Close the game first."; exit 1; }
want=""; need=0; add() { case " $want " in *" $1 "*) ;; *) want="$want $1"; [ -f "game/mcc/$1/.whole" ] || need=$((need + $2));; esac; }
for a in "$@"; do case "$a" in
  odst|halo3odst) add halo3odst 10;; reach|haloreach) add haloreach 19;; halo4) add halo4 49;; halo2) add halo2 53;; h2a|groundhog) add groundhog 9;; halo1) add halo1 16;;
  all) add halo3odst 10; add haloreach 19; add halo4 49; add halo2 53; add groundhog 9; add halo1 16;; *) echo "$use"; exit 1;; esac; done
free=$(df -g . | awk 'END{print $4}'); [ "$free" -gt $((need + 60)) ] || { echo "About $need GB to download, and the build needs some 60 GB more; $free GB are free."; exit 1; }
echo "To download: up to $need GB:$want"
# the file list also names what is there already, so that nothing is taken for a leftover
have=halo3; for g in halo3odst haloreach halo4 halo2 groundhog halo1; do case " $want " in *" $g "*) have="$have|$g";; *) [ -d game/mcc/$g ] && have="$have|$g";; esac; done
printf '%s\n' "regex:(?i)^(?!(?!($have)[\\\\/])(halo1|halo2|halo3|halo3odst|haloreach|halo4|groundhog)[\\\\/])(?!(_CommonRedist|installers)[\\\\/])(?!easyanticheat[\\\\/](?!settings\\.json\$)).+\$" > game/files-more.txt
third_party/depotdownloader/DepotDownloader -app 976730 -os windows -osarch 64 -qr -dir game/mcc -filelist game/files-more.txt
for g in $want; do [ -f "game/mcc/$g/$g.dll" ] || { echo "$g did not come. Run this again."; exit 1; }; touch "game/mcc/$g/.whole"; done
du -sh $(printf 'game/mcc/%s ' $want); echo "Next: ./build-mcc.sh && ./finish-app.sh"
