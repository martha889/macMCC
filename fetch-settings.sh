#!/bin/bash
# Gets one small file fetch-halo3.sh left out, from your own Steam account: easyanticheat/settings.json, which names the game to
# Epic's online service. None of the anti-cheat's own programs are downloaded. Sign-in is by QR code; no login is saved.
set -euo pipefail
cd "$(dirname "$0")"; T=game/settings-download; F=easyanticheat/settings.json
[ -s game/mcc/$F ] || {
  mkdir -p game; printf '%s\n' 'regex:(?i)^easyanticheat[\\/]settings\.json$' > game/files-settings.txt
  third_party/depotdownloader/DepotDownloader -app 976730 -os windows -osarch 64 -qr -dir "$T" -filelist game/files-settings.txt
  G=$(find "$T" -ipath "*/$F" -type f | head -1); [ -n "$G" ] || { echo "The file was not in the download."; exit 1; }
  /usr/bin/python3 -I -c 'import json,sys; d=json.load(open(sys.argv[1],encoding="utf-8-sig")); m=[k for k in ("productid","sandboxid","deploymentid") if not d.get(k)]; sys.exit("missing: "+", ".join(m) if m else 0)' "$G"
  mkdir -p game/mcc/easyanticheat; cp "$G" game/mcc/$F; }
mkdir -p build/mcc/data/easyanticheat; cp game/mcc/$F build/mcc/data/$F; echo "settings.json is in place."
