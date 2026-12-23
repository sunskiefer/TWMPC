#!/usr/bin/env bash
# the original engine (upstream/Source, unchanged) and the JUCE modules it uses, compiled for the target. Objects are kept between builds.
set -euo pipefail
cd "$(dirname "$0")/.."
ARCH="${ARCH:-armv7}"; JUCE="${JUCE:?path to JUCE 8.0.15}"; ZIG="${ZIG:-python3 -m ziglang}"
if [ "$ARCH" = aarch64 ]; then TGT="-target aarch64-linux-gnu.2.36 -ffp-contract=off"; BD=build/arm64
else TGT="-target arm-linux-gnueabihf.2.31 -mcpu=generic+v7a+vfp3d16-d32-neon+thumb2 -ffp-contract=off"; BD=build/arm; fi
mkdir -p "$BD/juce" build/engine
for f in PluginProcessor DrumEngine DrumSources Abdruck Presets; do for x in cpp h; do cmp -s upstream/Source/$f.$x build/engine/$f.$x || cp upstream/Source/$f.$x build/engine/; done; done
cp -u upstream/Source/Params.h src/shim/PluginEditor.h build/engine/
FL="$TGT -std=c++17 -O2 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -DNDEBUG=1 -w -include src/shim/AppConfig.h -Isrc/shim -Ibuild/engine -I$JUCE/modules"
one() { [ "$2" -nt "$1" ] || { echo "  $(basename "$1")"; $ZIG c++ $FL ${3:-} -c "$1" -o "$2"; }; }
export -f one; export ZIG FL
{ for m in core events data_structures audio_basics audio_formats dsp audio_processors_headless; do echo "$JUCE/modules/juce_$m/juce_$m.cpp $BD/juce/$m.o"; done
  for f in PluginProcessor DrumEngine DrumSources Abdruck Presets; do echo "build/engine/$f.cpp $BD/tw_$f.o -O3"; done; } | xargs -P2 -L1 bash -c 'one "$@"' _
