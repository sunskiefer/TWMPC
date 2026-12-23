#!/usr/bin/env bash
# TWMPC: the zips.  ./release.sh        armv7 + aarch64 + sdk (JUCE set as for build.sh; NOBUILD=1: pack what is already built)
set -euo pipefail
cd "$(dirname "$0")"; VER="$(cat VERSION)"; REL=third_party/mpc-release-tools; mkdir -p dist; rm -rf dist/*
for A in armv7 aarch64; do
  [ -n "${NOBUILD:-}" ] || ARCH=$A ./build.sh; BD=build/arm; [ $A = aarch64 ] && BD=build/arm64
  P="build/package"; [ $A = aarch64 ] && P=build/package-aarch64
  python3 $REL/release.py --so $BD/twmpc.so --id twmpc --repo sunskiefer/TWMPC --skin "build/skin/L'Cronx - VST - TWMPC" --extra "$P/L'Cronx - VST - TWMPC/data:data" --user-data data/user \
    --entry build/pluginlist-entry.xml --version "$VER" --license AGPL-3.0-only --about "TWMPC: TRAUNWERK, the granular drum machine by trockenmoos (Christoph Campregher), on MPC OS. Port by L'Cronx." -o dist/tmp
  Z="TWMPC-$VER-mpc-$A.zip"; S="$(mktemp -d)"; unzip -q "dist/tmp/$Z" -d "$S"; T="$S/TWMPC-$VER"; mkdir -p "$T/docs"
  cp README.md CHANGELOG.md LICENSE THIRD-PARTY.txt "$T/"; cp docs/USER-GUIDE.md "$T/docs/"
  python3 - "$T" <<'PY'
import hashlib, os, sys
t = sys.argv[1]; r = []
for d, _, f in os.walk(t):
    for x in sorted(f):
        p = os.path.join(d, x); q = os.path.relpath(p, t)
        if q != "SHA256SUMS": r.append((q, hashlib.sha256(open(p, "rb").read()).hexdigest()))
open(os.path.join(t, "SHA256SUMS"), "w").write("".join("%s  %s\n" % (h, q) for q, h in sorted(r)))
PY
  for f in install.sh uninstall.sh; do sh -n "$T/$f"; done; (cd "$T" && sha256sum -c SHA256SUMS >/dev/null)
  (cd "$S" && find "TWMPC-$VER" -type f | LC_ALL=C sort | zip -q -9 -X "$OLDPWD/dist/$Z" -@); rm -rf "$S"; echo "sh -n and SHA256SUMS fine: $Z"
done
python3 $REL/sdk_zip.py "dist/TWMPC-$VER-mpc-sdk.zip" "dist/TWMPC-$VER-mpc-armv7.zip" "dist/TWMPC-$VER-mpc-aarch64.zip"
rm -rf dist/tmp; ls -l dist
