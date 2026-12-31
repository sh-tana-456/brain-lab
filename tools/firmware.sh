#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
source firmware/board/target.sh
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
for name in u-boot-brain nkbin_maker; do
    src=$PWD/external/$name
    test -e "$src/.git" || { echo "Run git submodule update --init --recursive first" >&2; exit 1; }
    mkdir "$work/$name"
    git -c safe.directory="$src" -C "$src" archive HEAD | tar -x -C "$work/$name"
done
tree=$work/u-boot-brain
patch --batch --fuzz=0 -d "$tree" -p1 < patches/u-boot.patch
cp firmware/{menu,logo,keyboard,commands}/* firmware/board/brain_board.h "$tree/$BOARD_DIR/"
cp firmware/loader/brainapp.c "$tree/cmd/"
cp sdk/include/brain_api.h "$tree/include/"
export SOURCE_DATE_EPOCH=1735689600
make -C "$tree" CROSS_COMPILE=arm-linux-gnueabi- "$DEFCONFIG"
make -C "$tree" CROSS_COMPILE=arm-linux-gnueabi- -j"$JOBS" LOCALVERSION=-brain-lab u-boot.sb
make -C "$work/nkbin_maker" bsd-ce
"$work/nkbin_maker/bsd-ce" -o "$work/$OUTPUT" "$tree/u-boot.bin"
cp "$work/$OUTPUT" build/
sha256sum "build/$OUTPUT"
