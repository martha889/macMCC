#!/bin/bash
# Gets everything the build needs except the game itself: DAISY (its source, with patches/daisy.patch, and its released app for the
# shader tools), DepotDownloader, two Python packages, and Microsoft's Visual C++ runtime. Safe to run again.
set -euo pipefail
cd "$(dirname "$0")"; T=third_party; C=ad7f83d2211cc0b3f91a06b75d45bbc4fe5d2886
[ "$(uname -m)" = arm64 ] || { echo "This needs a Mac with Apple silicon."; exit 1; }
xcrun --sdk macosx --show-sdk-path >/dev/null 2>&1 || { echo "Install Apple's command line tools first: xcode-select --install"; exit 1; }
command -v cabextract >/dev/null || { echo "Install cabextract first: brew install cabextract"; exit 1; }
P=; for p in python3 python3.15 python3.14 python3.13 python3.12; do command -v $p >/dev/null && $p -c 'import sys; sys.exit(sys.version_info < (3, 12))' && { P=$p; break; }; done
[ -n "$P" ] || { echo "Install Python 3.12 or newer first: brew install python"; exit 1; }
get() { [ -f "$2" ] || { mkdir -p "$(dirname "$2")"; curl -fL --progress-bar -o "$2.part" "$1"; mv "$2.part" "$2"; }   # address, file, SHA-256
  echo "$3  $2" | shasum -a 256 -c - >/dev/null 2>&1 || { echo "$2 is not the expected file. Delete it and run this again."; exit 1; }; }

if [ ! -d $T/daisy ]; then echo "DAISY's source"; rm -rf $T/daisy.new; git init -q $T/daisy.new; git -C $T/daisy.new fetch -q --depth 1 https://github.com/nullmoth/daisy.git $C; git -C $T/daisy.new checkout -q FETCH_HEAD
  git -C $T/daisy.new apply --whitespace=nowarn "$PWD/patches/daisy.patch"; mv $T/daisy.new $T/daisy; fi
echo "DAISY's app"; get https://github.com/nullmoth/daisy/releases/download/v1.3/DAISY.zip $T/daisy-release/DAISY.zip e5fb2659d94db4a473eac02fbc589965631ef1f6595664c22aa909e615075cac
[ -d $T/daisy-release/x/DAISY.app ] || { mkdir -p $T/daisy-release/x; ditto -xk $T/daisy-release/DAISY.zip $T/daisy-release/x; }
echo "DepotDownloader"; get https://github.com/SteamRE/DepotDownloader/releases/download/DepotDownloader_3.4.0/DepotDownloader-macos-arm64.zip $T/depotdownloader/DepotDownloader-macos-arm64.zip 60e80c7c496f3f9a079cd3c62036b35d088c27bc0149baf38f009eb57a52f6a5
[ -x $T/depotdownloader/DepotDownloader ] || { ditto -xk $T/depotdownloader/DepotDownloader-macos-arm64.zip $T/depotdownloader; chmod 755 $T/depotdownloader/DepotDownloader; }
echo "Python packages"; [ -x .venv/bin/python ] || $P -m venv .venv; .venv/bin/python -m pip install -q --disable-pip-version-check capstone==5.0.9 ziglang==0.17.1
if [ ! -f build/vc/concrt140.dll ]; then echo "Microsoft's Visual C++ runtime"; mkdir -p build/vc; D=$(mktemp -d build/vc/x.XXXX); trap 'rm -rf "$D"' EXIT
  curl -fL --progress-bar -o "$D/vc.exe" https://aka.ms/vs/17/release/vc_redist.x64.exe; mkdir "$D/outer"; cabextract -q -d "$D/outer" "$D/vc.exe" 2>/dev/null
  for c in "$D"/outer/*; do case "$(file -b "$c")" in *Cabinet*) mkdir -p "$D/in/${c##*/}"; cabextract -q -d "$D/in/${c##*/}" "$c" 2>/dev/null;; esac; done
  f=$(find "$D/in" -iname 'concrt140.dll_amd64' | head -1); [ -n "$f" ] || { echo "concrt140.dll was not in Microsoft's package."; exit 1; }; file -b "$f" | grep -q 'x86-64' || { echo "concrt140.dll is not the 64-bit one."; exit 1; }; cp "$f" build/vc/concrt140.dll; fi
echo "Ready. Next: ./fetch-halo3.sh"
