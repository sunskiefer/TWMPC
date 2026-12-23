#!/usr/bin/env bash
# the ARM code under qemu: the packaged plugin through a stand-in host, then the pages and touches. TWMPC_TEST_DRIVES: a folder with internal/ and ssd/
set -euo pipefail; cd "$(dirname "$0")/.."; Z="python3 -m ziglang"; T="-target arm-linux-gnueabihf.2.31 -mcpu=generic+v7a+vfp3d16-d32-neon+thumb2"; O=build/arm; W=third_party/mpc-vst-plugins
$Z c++ $T -std=c++17 -O1 -w -D_FILE_OFFSET_BITS=64 -DTWMPC_VERSION='"test"' -include src/shim/AppConfig.h -Isrc -Isrc/shim -Ibuild -Ibuild/engine -I$W/wrapper -isystem $JUCE/modules tests/pages.cpp $O/engine.cpp.o $O/ui.cpp.o $O/keys.cpp.o $O/tw_*.o $O/juce/*.o -Wl,--gc-sections -lm -ldl -lpthread -lrt -o $O/pages
D=/tmp/twdata; rm -rf $D /tmp/twshots; cp -r data $D; rm -rf $D/user; mkdir -p /tmp/twshots
TWMPC_TEST_DRIVES="${TWMPC_TEST_DRIVES:-/tmp/drv}" qemu-arm -L /usr/arm-linux-gnueabihf $O/pages $D /tmp/twshots
# the whole packaged plugin on a pretend Force: display, touchscreen, a viewer's touchscreen, in each way of drawing
$Z cc $T -shared -fPIC -o $O/force_mpc.so tests/force_mpc.c; $Z c++ $T -std=c++17 -O1 -w -rdynamic tests/force.cpp -o $O/force -ldl -lpthread
P="$PWD/build/package/L'Cronx - VST - TWMPC"; python3 tests/force.py "$P" /tmp/force; rm -rf /tmp/force/plugin; cp -r "$P" /tmp/force/plugin
for m in picture copy layer unseen; do echo "== $m"; qemu-arm -L /usr/arm-linux-gnueabihf $O/force /tmp/force/plugin/twmpc.so "$PWD/$O/force_mpc.so" /tmp/force $m; done
