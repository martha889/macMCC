#!/bin/bash
# Prepares the games' shaders before you play. Without this each one is compiled when the game first draws with it, and the picture
# stops for up to a second or two (a cutscene can lose a moment). Run it once after fetching games; again after a macOS update.
#   ./prepare-shaders.sh            all the games that are here      ./prepare-shaders.sh halo3odst haloreach
set -euo pipefail
cd "$(dirname "$0")"; L=$PWD/build/mcc/learn
pgrep -f "^build/mcc/mcc.app/Contents/MacOS/mcc" >/dev/null && { echo "Close the game first."; exit 1; }
[ -d "$L" ] || { echo "Run ./build-mcc.sh and ./finish-app.sh first."; exit 1; }
[ $# -gt 0 ] || set -- halo3 halo3odst haloreach halo4 groundhog halo2 halo1
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"; clang -w -fobjc-arc -O2 -arch arm64 tools/shaderprep.m -framework Metal -framework Foundation -o build/shaderprep
W=$(mktemp -d "$PWD/build/shaders.XXXXXX"); trap 'rm -rf "$W"' EXIT; F=()
for g in "$@"; do [ -d "game/mcc/$g" ] || { echo "$g is not here"; continue; }; while IFS= read -r -d '' f; do F+=("$f"); done < <(find "game/mcc/$g" -type f \( -name '*.map' -o -name '*.dll' -o -name '*.bin' \) -print0); done
[ ${#F[@]} -gt 0 ] || exit 1
build/shaderprep find "$W" "$L" "${F[@]}"; python3 -B tools/shaderprep.py "$W" "$L"; build/shaderprep compile "$L"
