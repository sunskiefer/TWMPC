#!/usr/bin/env bash
# TWMPC: build the plugin. ARM only.   JUCE=/path/to/JUCE-8.0.15 ./build.sh            the Force and Gen1 MPCs (armv7)  -> build/package
#                                      ARCH=aarch64 JUCE=... ./build.sh                 Gen2 MPCs                        -> build/package-aarch64
set -euo pipefail
cd "$(dirname "$0")"
export ARCH="${ARCH:-armv7}" ZIG="${ZIG:-python3 -m ziglang}" JUCE="${JUCE:?set JUCE to a JUCE 8.0.15 checkout}"
W=third_party/mpc-vst-plugins; NAME="L'Cronx - VST - TWMPC"; VER="$(cat VERSION)"
if [ "$ARCH" = aarch64 ]; then TGT="-target aarch64-linux-gnu.2.36 -ffp-contract=off"; BD=build/arm64; GMAX=2.36; PR=build/package-aarch64
else TGT="-target arm-linux-gnueabihf.2.31 -mcpu=generic+v7a+vfp3d16-d32-neon+thumb2 -ffp-contract=off"; BD=build/arm; GMAX=2.31; PR=build/package; fi
mkdir -p build/tools "$BD"
python3 tools/bank.py; python3 tools/gen.py
[ -x build/tools/shadow_art ] || gcc -O2 -w -I$W/tools/vendor/force-shadow/tools -x c -o build/tools/shadow_art $W/tools/shadow_art.c -lm
rm -rf build/skin; SHADOW_ART="$PWD/build/tools/shadow_art" python3 $W/tools/gen_vst.py vst.json 2>&1 | grep -vE "filmstrip is over|QLINK Q-Link" || true
[ -f build/params.h ] && [ -f "build/skin/$NAME/Plugin Skins/sh_none.png" ]
tools/engine.sh
CO="$TGT -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -DNDEBUG=1 -D_FILE_OFFSET_BITS=64 -Isrc -Ibuild -I$W/wrapper -DTWMPC_VERSION=\"$VER\""
CO="${CO//\"/\\\"}"
for f in src/screen.c src/frame_hook.c $W/wrapper/vst2_wrap.c; do x=""; case $f in *vst2*|*frame_hook*) x=-w;; esac; eval $ZIG cc $CO -std=gnu11 -Wall $x -c "$f" -o "$BD/$(basename "$f").o"; done
for f in src/engine.cpp src/ui.cpp build/keys.cpp; do eval $ZIG c++ $CO -std=c++17 -Wall -Wno-misleading-indentation -Wno-unused-function -include src/shim/AppConfig.h -Isrc/shim -Ibuild/engine -isystem $JUCE/modules -c "$f" -o "$BD/$(basename "$f").o"; done
printf '{\n  global: VSTPluginMain;\n  local: *;\n};\n' > "$BD/exports.map"
OB="$BD/screen.c.o $BD/frame_hook.c.o $BD/vst2_wrap.c.o $BD/engine.cpp.o $BD/ui.cpp.o $BD/keys.cpp.o $BD/tw_*.o $BD/juce/*.o"
$ZIG c++ $TGT -shared -fPIC -Wl,--no-undefined -Wl,--version-script="$BD/exports.map" -Wl,--gc-sections -Wl,-s $OB -lm -ldl -lpthread -lrt -o "$BD/twmpc.so"
MAXV="$(readelf -V "$BD/twmpc.so" | grep -o 'GLIBC_[0-9.]*' | sed 's/GLIBC_//' | sort -uV | tail -1)"; [ "$(printf '%s\n%s\n' "$MAXV" "$GMAX" | sort -V | tail -1)" = "$GMAX" ] || { echo "needs glibc $MAXV"; exit 1; }
readelf -d "$BD/twmpc.so" | grep NEEDED; echo "highest glibc symbol: $MAXV"
for s in "TWMPC's page found" "frame mode: painted" "touch: %s" "DELETE" "listening to"; do grep -qaF "$s" "$BD/twmpc.so" || { echo "missing in twmpc.so: $s"; exit 1; }; done
P="$PR/$NAME"; rm -rf "$PR"; mkdir -p "$P"; cp -r "build/skin/$NAME/." "$P/"; cp "$BD/twmpc.so" "$P/"; cp -r data "$P/data"; rm -rf "$P/data/user"; mkdir -p "$P/data/user"; cp tools/user-readme.txt "$P/data/user/README.txt"
echo "-> $P ($(du -sh "$PR" | cut -f1))"
