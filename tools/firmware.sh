#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/.."
source firmware/board/target.sh
work=$PWD/build/firmware
# Keep the large U-Boot tree on Linux when the checkout is on a Windows drive.
if [[ -n ${WSL_DISTRO_NAME:-} && $(pwd -P) == /mnt/[a-z]/* ]]; then
    project=$(pwd -P | sha256sum | cut -c1-16)
    work=${XDG_CACHE_HOME:-$HOME/.cache}/brain-lab/$project
fi
mkdir -p "$work"
echo "Firmware cache: $work"
files=(firmware/{menu,logo,keyboard,commands}/* firmware/board/brain_board.h)
inputs=(patches/u-boot.patch firmware/board/target.sh tools/firmware.sh)
declare -A revisions
for name in u-boot-brain nkbin_maker; do
    src=$PWD/external/$name
    test -e "$src/.git" || { echo "Run git submodule update --init --recursive first" >&2; exit 1; }
    revisions[$name]=$(git -c safe.directory="$src" -C "$src" rev-parse HEAD)
done
key=$({
    printf '%s\n' "${revisions[@]}" "${files[@]}"
    sha256sum "${inputs[@]}"
    arm-linux-gnueabi-gcc -dumpfullversion
    gcc -dumpfullversion
} | sha256sum)
tree=$work/src/u-boot-brain
export SOURCE_DATE_EPOCH=1735689600
if [[ ${CLEAN:-0} == 1 || ! -f $tree/.config || $(cat "$work/key" 2>/dev/null || :) != "$key" ]]; then
    if [[ -e $work/src && ! -f $work/.brain-generated ]]; then
        echo "Not a generated cache: $work/src" >&2
        exit 1
    fi
    touch "$work/.brain-generated"
    rm -f -- "$work/key"
    rm -rf -- "$work/src"
    for name in u-boot-brain nkbin_maker; do
        src=$PWD/external/$name
        mkdir -p "$work/src/$name"
        git -c safe.directory="$src" -C "$src" archive "${revisions[$name]}" | tar -x -C "$work/src/$name"
    done
    patch --batch --fuzz=0 -d "$tree" -p1 < patches/u-boot.patch
    make -C "$tree" CROSS_COMPILE=arm-linux-gnueabi- "$DEFCONFIG"
    echo "$key" > "$work/key"
fi
copy_changed() {
    cmp -s "$1" "$2" || cp "$1" "$2"
}
for file in "${files[@]}"; do
    copy_changed "$file" "$tree/$BOARD_DIR/${file##*/}"
done
copy_changed firmware/loader/brainapp.c "$tree/cmd/brainapp.c"
copy_changed firmware/loader/brain_loader.h "$tree/include/brain_loader.h"
copy_changed sdk/include/brain_api.h "$tree/include/brain_api.h"
if [[ ${1:-} == --internal ]]; then
    make -C "$tree" CROSS_COMPILE=arm-linux-gnueabi- -j"$JOBS" LOCALVERSION=-brain-lab BRAIN_INTERNAL=1 u-boot.bin
    LC_ALL=C arm-linux-gnueabi-readelf -h "$tree/u-boot" | grep -E 'Entry point address: +0x40200000$' ||
        { echo "Unexpected U-Boot entry point" >&2; exit 1; }
    mkdir -p build/internal
    copy_changed "$tree/u-boot.bin" build/internal/u-boot.bin
    exit 0
fi
make -C "$tree" CROSS_COMPILE=arm-linux-gnueabi- -j"$JOBS" LOCALVERSION=-brain-lab BRAIN_INTERNAL= u-boot.sb
make -C "$work/src/nkbin_maker" bsd-ce
"$work/src/nkbin_maker/bsd-ce" -o "$work/$OUTPUT" "$tree/u-boot.bin"
copy_changed "$work/$OUTPUT" "build/$OUTPUT"
sha256sum "build/$OUTPUT"
