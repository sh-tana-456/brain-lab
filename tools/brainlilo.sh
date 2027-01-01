#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/.."
source firmware/board/target.sh
src=$PWD/external/brainlilo
work=$PWD/build/internal
dest=$PWD/build/BrainLILO
prefix=${CEGCC_PREFIX:-$PWD/build/cegcc}
if [[ ! -x $prefix/bin/arm-mingw32ce-g++ ]]; then
    echo "Install CeGCC with bash tools/get-cegcc.sh or set CEGCC_PREFIX." >&2
    exit 1
fi
test -e "$src/.git" || { echo "Run make setup to fetch BrainLILO" >&2; exit 1; }
mkdir -p "$work" "$dest"
# Patch a disposable copy, leaving the pinned submodule untouched.
tree=$(mktemp -d "$work/lilo.XXXXXX")
trap 'rm -rf -- "$tree"' EXIT
git -c safe.directory="$src" -C "$src" archive HEAD | tar -x -C "$tree"
patch --batch --fuzz=0 -d "$tree" -p1 <patches/brainlilo.patch
printf '#define BRAIN_CE_MODEL L"%s"\n' "$CE_MODEL" >"$tree/target.h"
make -C "$tree" -j3 PREFIX="$prefix"
cp "$tree/BrainLILO.exe" "$dest/AppMain.exe"
cp "$tree/BrainLILO.dll" "$tree/BrainLILODrv.dll" "$work/u-boot.bin" "$dest/"
cp "$tree/LICENSE" "$dest/BrainLILO-LICENSE.txt"
: >"$dest/index.din"
echo "Windows CE: copy build/BrainLILO to the internal app folder."
