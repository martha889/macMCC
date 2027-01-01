#!/bin/bash
# Builds tests/winapi.c as a Windows program, converts it with DAISY and runs it.
cd "$(dirname "$0")/.." || exit 1; mkdir -p build/t/in build/sys
rm -f build/t/in/winapi.exe   # never run an old build after a compile error
.venv/bin/python -m ziglang cc -target x86_64-windows-gnu -O1 -o build/t/in/winapi.exe tests/winapi.c -lws2_32 -lbcrypt -ladvapi32 -lcrypt32 -lole32 -lwinhttp -ld3d11 -ldxguid -luser32 2>&1 | grep -E 'error|undefined'; rm -f build/t/in/*.pdb
[ -f build/t/in/winapi.exe ] || { echo "error: the test program did not compile"; exit 1; }
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)" DAISY_HOST=local DAISY_SYS=$PWD/build/sys DAISY_OUT=$PWD/build/t/app DAISY_CACHE=$PWD/build/t/cache; mkdir -p build/t/cache
.venv/bin/python -B third_party/daisy/tools/daisy64.py build/t/in winapi.exe winapi --arch arm64 --append build/sys-mcc/vcruntime140.dll,game/mcc/d3dcompiler_47.dll > build/t/build.txt 2>&1 || { grep -v '^@P' build/t/build.txt | tail; exit 1; }
[ -f build/t/key.pem ] || openssl req -x509 -newkey rsa:2048 -nodes -keyout build/t/key.pem -out build/t/cert.pem -days 3650 -subj /CN=localhost 2>/dev/null
python3 tests/server.py build/t/cert.pem build/t/key.pem & s=$!; trap 'kill $s 2>/dev/null' EXIT; sleep 1
# the shader converter, where the program looks for it: beside its own bundle
B=$(cd build/t/app && dirname "$(readlink bin 2>/dev/null || echo ./bin)" | sed 's#/Contents/MacOS$##'); B=$PWD/build/t/app/${B#$PWD/build/t/app/}; mkdir -p "$B/Contents/Helpers" build/t/learn
printf '#!/bin/sh\nexec "%s" -I -B "%s" "$@"\n' "$PWD/.venv/bin/python" "$PWD/third_party/daisy/tools/dxone.py" > "$B/Contents/Helpers/dxshader"; chmod 755 "$B/Contents/Helpers/dxshader"
HANGTEST=1 W64_HANGLOG=1 W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/hang.txt 2>&1 & hp=$!
W64_LEARN_DIR=$PWD/build/t/learn W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/run.txt 2>&1; r=$?; wait $hp; hr=$?; grep -v '^ok' build/t/run.txt
# all of it again with the program's memory in one region, as Halo 4 and Reach need it (W64_NEAR)
W64_NEAR=other.dll,winapi.exe NEAR_ON=1 W64_LEARN_DIR=$PWD/build/t/learn W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/near.txt 2>&1 || r=1; grep -E '^FAIL|checks,|places of' build/t/near.txt | sed 's/^/memory close together: /'
# Command-Shift, as macOS sends it when it takes a screenshot shortcut
KEYTEST=1 W64_KEYS="1:128 2:177" W64_TRACE=1 W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/keys.txt 2>&1 && [ "$(grep -c '^ok' build/t/keys.txt)" = 2 ] && echo "modifier keys: ok" || { echo "FAIL modifier keys"; grep -v '^ok' build/t/keys.txt | tail -5; r=1; }
p=$(grep -aoE 'test key 128|not in front|mouse given back|mouse taken|pointer hidden$|pointer shown' build/t/keys.txt | tr '\n' ',')
case "$p" in *"not in front"*) echo "pointer after Command: not checked (another program came to the front)";; *"mouse given back,pointer shown,mouse taken,pointer hidden,"*) echo "pointer after Command: ok";; "pointer hidden,test key 128,"*) echo "FAIL pointer after Command: $p"; r=1;; *) echo "pointer after Command: not checked (the test was not in front)";; esac
[ $hr = 0 ] && grep -aq 'called from: winapi.exe+' build/t/hang.txt && grep -aqE 'signalled 5\.[0-9]+ s ago by thread [0-9]+ \(1 times\): winapi.exe\+' build/t/hang.txt && [ "$(grep -ac 'hang: thread' build/t/hang.txt)" -ge 2 ] && echo "stuck wait report: ok" || { echo "FAIL stuck wait report"; cat build/t/hang.txt; r=1; }
rm -rf build/t/glow; mkdir -p build/t/glow; GLOWTEST=1 W64_GLOW=1.2 W64_CAPTURE=$PWD/build/t/glow W64_LEARN_DIR=$PWD/build/t/learn W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/glow.txt 2>&1 && grep -aq 'glow 1: draw 1 adds 6000 bright pixels (max 8, 0 not a number), at 400,50 to 499,109' build/t/glow.txt && [ "$(grep -ac 'draw [0-9]* adds' build/t/glow.txt)" = 1 ] && [ "$(grep -c 'ps cb0 .*\[0\] 8 8 8 8' build/t/glow/glow1/frame.txt)" = 1 ] && echo "glow recorder: ok" || { echo "FAIL glow recorder"; tail -12 build/t/glow.txt; r=1; }
PEEKTEST=1 W64_EXC=1 W64_PEEK_FILE=$PWD/build/t/peek.bin W64_PEEK='winapi.exe,>20000|winapi.exe,@2|winapi.exe,3c,+,@4,winapi.exe,+,=20|$2,@4|10,@8|1,+' W64_ROOT=$PWD/build/t/app/data build/t/app/bin > build/t/peek.txt 2>&1; k=0
for w in 'registers rax ' 'peek $1 winapi.exe,@2: 5a4d$' 'written to a file' '+000 00004550 ' 'peek $3 $2,@4: 4550$' 'peek $4 10,@8: not readable' 'peek $5 1,+: not understood'; do grep -aq -- "$w" build/t/peek.txt || { echo "missing: $w"; k=1; }; done; [ "$(head -c 2 build/t/peek.bin)" = MZ ] || { echo "missing: memory file"; k=1; }; [ $k = 0 ] && echo "crash report: ok" || { echo "FAIL crash report"; r=1; }
# the kept sign-in, in a keychain item of its own that is gone again at the end
export W64_ROOT=$PWD/build/t/app/data W64_KEYCHAIN="DAISY test $$"; there() { security find-generic-password -s "$W64_KEYCHAIN" >/dev/null 2>&1; }
kc() { KCTEST=$1 build/t/app/bin >> build/t/kc.txt 2>&1; }; : > build/t/kc.txt
if kc w && there && kc r && kc d && ! there && ! kc r && ! grep -q 'failed' build/t/kc.txt; then echo "keychain: ok"; else echo "FAIL keychain"; cat build/t/kc.txt; r=1; fi
there && security delete-generic-password -s "$W64_KEYCHAIN" >/dev/null 2>&1
exit $r
