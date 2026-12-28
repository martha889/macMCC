#!/bin/bash
# Downloads ONLY the .exe/.dll files of Halo MCC (Windows, app 976730) from your own Steam account,
# so feasibility can be checked before the full download. Sign-in is by QR code in the Steam mobile app;
# no password is typed and no login is saved.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p probe
printf 'regex:(?i).*\\.(exe|dll)$\n' > probe/files.txt
third_party/depotdownloader/DepotDownloader -app 976730 -os windows -osarch 64 -qr \
  -dir probe/mcc -filelist probe/files.txt
du -sh probe/mcc
