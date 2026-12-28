#!/bin/bash
# Builds tests/winapi.c as a Windows program, converts it with DAISY and runs it.
cd "$(dirname "$0")/.." || exit 1; mkdir -p build/t/in build/sys
rm -f build/t/in/winapi.exe   # never run an old build after a compile error
.venv/bin/python -m ziglang cc -target x86_64-windows-gnu -O1 -o build/t/in/winapi.exe tests/winapi.c -lws2_32 -lbcrypt -ladvapi32 -lcrypt32 -lole32 -lwinhttp -ld3d11 -ldxguid -luser32 2>&1 | grep -E 'error|undefined'; rm -f build/t/in/*.pdb
[ -f build/t/in/winapi.exe ] || { echo "error: the test program did not compile"; exit 1; }
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)" DAISY_HOST=local DAISY_SYS=$PWD/build/sys DAISY_OUT=$PWD/build/t/app
.venv/bin/python -B third_party/daisy/tools/daisy64.py build/t/in winapi.exe winapi --arch arm64 --append build/sys-mcc/vcruntime140.dll,game/mcc/d3dcompiler_47.dll > build/t/build.txt 2>&1 || { grep -v '^@P' build/t/build.txt | tail; exit 1; }
[ -f build/t/key.pem ] || openssl req -x509 -newkey rsa:2048 -nodes -keyout build/t/key.pem -out build/t/cert.pem -days 3650 -subj /CN=localhost 2>/dev/null
python3 tests/server.py build/t/cert.pem build/t/key.pem & s=$!; trap 'kill $s 2>/dev/null' EXIT; sleep 1
# the shader converter, where the program looks for it: beside its own bundle
B=$(cd build/t/app && dirname "$(readlink bin 2>/dev/null || echo ./bin)" | sed 's#/Contents/MacOS$##'); B=$PWD/build/t/app/${B#$PWD/build/t/app/}; mkdir -p "$B/Contents/Helpers" build/t/learn
printf '#!/bin/sh\nexec "%s" -I -B "%s" "$@"\n' "$PWD/.venv/bin/python" "$PWD/third_party/daisy/tools/dxone.py" > "$B/Contents/Helpers/dxshader"; chmod 755 "$B/Contents/Helpers/dxshader"
W64_LEARN_DIR=$PWD/build/t/learn W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/run.txt 2>&1; r=$?; grep -v '^ok' build/t/run.txt
# the kept sign-in, in a keychain item of its own that is gone again at the end
export W64_ROOT=$PWD/build/t/app/data W64_KEYCHAIN="DAISY test $$"; there() { security find-generic-password -s "$W64_KEYCHAIN" >/dev/null 2>&1; }
kc() { KCTEST=$1 build/t/app/bin >> build/t/kc.txt 2>&1; }; : > build/t/kc.txt
if kc w && there && kc r && kc d && ! there && ! kc r && ! grep -q 'failed' build/t/kc.txt; then echo "keychain: ok"; else echo "FAIL keychain"; cat build/t/kc.txt; r=1; fi
there && security delete-generic-password -s "$W64_KEYCHAIN" >/dev/null 2>&1
exit $r
