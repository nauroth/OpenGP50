#!/bin/bash
# OpenGP50: the GP-5 image must stay byte-identical to upstream's. Builds each firmware under firmwares/ for the
# GP-5 from this working tree and from the last upstream commit merged in, and compares the images.
#   tools/test_board_bytes.sh [base]      base: a commit (default: git merge-base HEAD upstream/main)
# Needs the cross-compilers (release/setup-toolchain.sh), so tools/test_all.sh doesn't run it.
set -euo pipefail
cd "$(dirname "$0")/.."
BASE=${1:-$(git merge-base HEAD upstream/main)}
T=$(mktemp -d)
trap 'git worktree remove --force "$T/base" >/dev/null 2>&1 || true; rm -rf "$T"' EXIT
git worktree add -q --detach "$T/base" "$BASE"
ln -s "$PWD/fw-build" "$T/base/fw-build"      # the compilers, not in git
fails=0
for d in firmwares/*/; do
  fw=$(basename "$d")
  [ -f "$T/base/firmwares/$fw/firmware.json" ] || { echo "skip $fw (not in $BASE)"; continue; }
  "$T/base/platform/build_firmware.sh" "$fw" "$T/base_$fw.bin" >"$T/log" 2>&1 || { tail -20 "$T/log"; exit 1; }
  platform/build_firmware.sh --board gp5 "$fw" "$T/new_$fw.bin" >"$T/log" 2>&1 || { tail -20 "$T/log"; exit 1; }
  if cmp -s "$T/base_$fw.bin" "$T/new_$fw.bin"; then echo "ok   $fw: GP-5 image byte-identical to ${BASE:0:7}"
  else echo "FAIL $fw: GP-5 image differs from ${BASE:0:7}"; fails=$((fails + 1)); fi
done
exit $((fails > 0))
