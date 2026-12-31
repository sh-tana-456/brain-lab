#!/bin/bash
# Run in a private mount namespace from WSL.
set -eu
source "$(dirname "$0")/paths.sh"
r=$PWD/rootfs
mount -t proc proc "$r/proc"
mount --rbind /dev "$r/dev"
export QEMU_CPU=arm926
chroot "$r" /usr/sbin/sshd -D -e -p 25227 -o ListenAddress=127.0.0.1 -o PidFile=/run/brain-test.pid >ssh-test.log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 2
runuser -u "$owner" -- ssh -R 127.0.0.1:1080 -o ExitOnForwardFailure=yes -p 25227 -i "$home"/.ssh/brain_lab -o StrictHostKeyChecking=yes -o HostKeyAlias=192.168.77.2 -o UserKnownHostsFile="$home"/.ssh/brain_lab_hosts -o BatchMode=yes -o ConnectTimeout=10 brain@127.0.0.1 'id; dpkg --print-architecture; apt --version; sleep 30' &
client=$!
sleep 3
chroot "$r" apt-get -o Acquire::https::Proxy=socks5h://127.0.0.1:1080 -o APT::Update::Error-Mode=any update
wait "$client"
