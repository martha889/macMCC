#!/bin/bash
# Downloads MCC's shared files plus Halo 3 only (Windows, app 976730) from your own Steam account into game/mcc.
# Leaves out the other Halo games. Safe to run again: finished files are checked and kept.
# Sign-in is by QR code in the Steam mobile app; no password is typed and no login is saved.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p game
printf '%s\n' 'regex:(?i)^(?!(halo1|halo2|halo3odst|haloreach|halo4|groundhog|_CommonRedist|installers)[\\/])(?!easyanticheat[\\/](?!settings\.json$)).+$' > game/files.txt
third_party/depotdownloader/DepotDownloader -app 976730 -os windows -osarch 64 -qr \
  -dir game/mcc -filelist game/files.txt
du -sh game/mcc
