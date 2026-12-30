#!/bin/bash
# Adds DAISY's shader tools to build/mcc/mcc.app (as DAISY's own app/convert.sh does): Direct3D 11 shaders are turned
# into Metal ones the first time the game uses them and kept in build/mcc/learn.
set -euo pipefail
cd "$(dirname "$0")"; X=$PWD/third_party/daisy-release/x/DAISY.app/Contents/Resources; K=$PWD/third_party/daisy; A=$PWD/build/mcc/mcc.app/Contents
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"; mkdir -p build/mcc/learn/d3d9 "$A/Helpers" "$A/Frameworks" "$A/Resources/dx/tools" "$A/Resources/dx/pe2mac"
clang -arch arm64 -dynamiclib -o build/abtrace.dylib tools/abtrace.c   # run-mcc.sh loads it
clang -arch arm64 -O1 -w -DDAISY_BUILDER -o "$A/Helpers/shtool" "$K/tools/shtool.c" "$K/runtime/d3d9_shader.c" "$K/runtime/d3d9_ff.c"
[ -d "$A/Resources/dx/py" ] || cp -cR "$X/py/arm64" "$A/Resources/dx/py"
cp "$K/tools/dxone.py" "$A/Resources/dx/tools/"; cp "$K/pe2mac/dxbc.py" "$A/Resources/dx/pe2mac/"
printf '#!/bin/sh\nPATH=/usr/bin:/bin:/usr/sbin:/sbin; export PATH\nd="${0%%/*}/../Resources/dx"\nPYTHONDONTWRITEBYTECODE=1 exec "$d/py/bin/python3" -I -B "$d/tools/dxone.py" "$@"\n' > "$A/Helpers/dxshader"
cp "$X/bin/hlslc" "$A/Helpers/hlslc"; cp "$X/kit/sc/bin/conv12" "$X/kit/sc/bin/dxbc2dxil" "$A/Helpers/" ; cp "$X/kit/sc/lib/libmetalirconverter.dylib" "$A/Frameworks/"
chmod 755 "$A/Helpers/"*; install_name_tool -add_rpath @executable_path/../Frameworks "$A/Helpers/conv12" 2>/dev/null || true
for f in "$A/Helpers/"* "$A/Frameworks/libmetalirconverter.dylib"; do codesign -s - -f "$f" 2>/dev/null; done
# The Keychain's "Always Allow" holds for one exact build of an app that is not signed with a certificate. To keep it across builds, put the
# number of a signing certificate of yours (from: security find-identity -v -p codesigning) in build/sign-id, which git leaves out.
I=$(cat build/sign-id 2>/dev/null || echo -)
codesign -s "$I" --timestamp=none -f "$PWD/build/mcc/mcc.app" && codesign -v "$PWD/build/mcc/mcc.app" && echo "app ready"
