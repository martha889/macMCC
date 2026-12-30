#!/bin/bash
# Converts your own copy of MCC (game/mcc, from fetch-halo3.sh) into build/mcc/mcc.app. Rebuilds use build/cache.
# Networking is on for the Xbox sign-in (OFFLINE=1 turns it off). The anti-cheat is left out: campaign and custom games only, no matchmaking.
set -uo pipefail
cd "$(dirname "$0")"; R=$PWD; K=$R/third_party/daisy-release/x/DAISY.app/Contents/Resources; O=$R/build/mcc
pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null && { echo "The game is running: not rebuilt."; exit 75; }
[ -f build/vc/concrt140.dll ] && [ -d "$K" ] || { echo "Run ./setup.sh first."; exit 1; }
[ -f game/mcc/MCC/Binaries/Win64/MCC-Win64-Shipping.exe ] || { echo "Run ./fetch-halo3.sh first."; exit 1; }
mkdir -p build/sys-mcc build/cache "$O"
cp -c "$K/kit/sys/"*.dll build/vc/concrt140.dll build/sys-mcc/
[ -d "$O/data" ] || cp -cRp game/mcc "$O/data"   # an APFS clone: takes no second 31 GB
# the other games that fetch-games.sh has brought: their files, and their engines, in an order that moves nothing translated before
G=game/mcc; MORE=; NAMES=; for g in halo3odst haloreach halo4 groundhog halo2 halo1; do [ -f "$G/$g/.whole" ] || continue
  [ -f "$O/data/$g/.whole" ] || { rm -rf "$O/data/$g.new"; cp -cRp "$G/$g" "$O/data/$g.new" && rm -rf "$O/data/$g" && mv "$O/data/$g.new" "$O/data/$g"; }
  case $g in halo2) l="mss64.dll MOPP.dll halo2.dll";; halo1) l="fmodex64.dll fmod_event_net64.dll halo1.dll";; *) l=$g.dll;; esac
  for f in $l; do MORE=$MORE,$G/$g/$f; NAMES=$NAMES,$(echo $f | tr A-Z a-z); done; done
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)" MACOSX_DEPLOYMENT_TARGET=14.0 DAISY_HOST=local DAISY_OUT=$O DAISY_SYS=$R/build/sys-mcc DAISY_CACHE=$R/build/cache DAISY_CEF=off DAISY_EXE_HIGH=1
S=$K/kit/sc; export DAISY_DXC=$S/bin/dxc DAISY_DXLIB=$S/lib/libdxcompiler.dylib DAISY_DXASM=$S/bin/dxasm DAISY_DXBC2DXIL=$S/bin/dxbc2dxil DAISY_CONV12=$S/bin/conv12
SKIP=xaudio2_9redist.dll,sc_dll.dll,partywin7.dll,d3dcompiler_43.dll,d3dcompiler_47.dll,libegl.dll,libglesv2.dll,widevinecdmadapter.dll,gfsdk_aftermath_lib.x64.dll,winpixeventruntime.dll
.venv/bin/python -B third_party/daisy/tools/daisy64.py game/mcc/MCC/Binaries/Win64 MCC-Win64-Shipping.exe mcc --arch arm64 --top game/mcc --plugins --anticheat-off -no-eac ${OFFLINE:+--offline} --skip $SKIP$NAMES --append game/mcc/d3dcompiler_47.dll$MORE "$@" > build/mcc.log 2>&1
r=$?; grep -v '^@P' build/mcc.log | tail -${TAIL:-25}; exit $r
