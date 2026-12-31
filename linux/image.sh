#!/bin/bash
set -euo pipefail
source "$(dirname "$0")/paths.sh"
fw=$base/brain-firmware
boot=$fw/linux-brain/arch/arm/boot
dt=$(sed -n 's/^CONFIG_DEFAULT_FDT_FILE="\(.*\)"/\1/p' "$fw/u-boot-brain/.config")
test -f "$boot/dts/$dt"
test -x rootfs/usr/sbin/sshd
if findmnt -rn -o TARGET | grep -q "^$PWD/rootfs"; then exit 1; fi
install -m755 "$lab/linux/gadget.sh" rootfs/usr/local/sbin/brain-usb
cp "$boot/dts/$dt" "$dt"
node=/ahb@80080000/usb@80080000
fdtput -t s "$dt" "$node" dr_mode peripheral
fdtput -d "$dt" "$node" vbus-supply
test "$(fdtget "$dt" "$node" dr_mode)" = peripheral
umask 077
truncate -s 0 boot.fat
truncate -s 64M boot.fat
mkfs.fat -F 32 -n BOOT -h 2048 boot.fat
mcopy -i boot.fat "$lab/build/boot-input/"{edsa3exe.bin,hello.app,pairs.app,BRNSETUP.INI} "$boot/zImage" "$dt" ::
mdir -i boot.fat ::
fsck.fat -n boot.fat
truncate -s 0 root.ext4
truncate -s 1695M root.ext4
mkfs.ext4 -q -F -b 4096 -L rootfs -m 1 -O ^orphan_file -d rootfs root.ext4
e2fsck -fn root.ext4
debugfs -R 'stat /swapfile' root.ext4 2>/dev/null | head -9
truncate -s 0 brain.img
truncate -s 1760M brain.img
printf 'label: dos\nstart=2048,size=131072,type=b\nstart=133120,type=83\n' | sfdisk brain.img
dd if=boot.fat of=brain.img bs=1M seek=1 conv=notrunc,sparse status=none
dd if=root.ext4 of=brain.img bs=1M seek=65 conv=notrunc,sparse status=none
sha256sum brain.img >brain.sha256
chown "$owner:$(id -gn "$owner")" brain.img brain.sha256
cp brain.img "$lab/build/brain.img"
cp brain.sha256 "$lab/build/"
cd "$lab/build"
sha256sum -c brain.sha256
