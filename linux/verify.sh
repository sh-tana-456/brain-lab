#!/bin/bash
set -euo pipefail
source "$(dirname "$0")/paths.sh"
r=$PWD/rootfs
mount --bind /etc/resolv.conf "$r/etc/resolv.conf"
mount -t proc proc "$r/proc"
mount --bind /dev "$r/dev"
export QEMU_CPU=arm926
chroot "$r" apt-get -o APT::Update::Error-Mode=any update
chroot "$r" apt-get -s install curl | tail -5
chroot "$r" /usr/sbin/sshd -T | grep -E '^(permitrootlogin|passwordauthentication|pubkeyauthentication|allowusers|hostkey )'
chroot "$r" apt-get clean
