#!/bin/bash
set -euo pipefail
source "$(dirname "$0")/paths.sh"
r=$PWD/rootfs
src=$lab/linux
test -f "$r/etc/debian_version"
test ! -d "$r/debootstrap"
export QEMU_CPU=arm926
chroot "$r" id brain >/dev/null 2>&1 || chroot "$r" useradd -m -G sudo -s /bin/bash brain
umask 077
if [ ! -e brain.pass ]; then
    openssl rand -hex 8 >brain.pass
    chown "$owner:$(id -gn "$owner")" brain.pass
fi
printf "brain:%s\n" "$(cat brain.pass)" | chroot "$r" chpasswd
umask 022
install -d -m700 -o1000 -g1000 "$r/home/brain/.ssh"
install -m600 -o1000 -g1000 "$home"/.ssh/brain_lab.pub "$r/home/brain/.ssh/authorized_keys"
cat >"$r/etc/ssh/sshd_config.d/10-lab.conf" <<EOF
PermitRootLogin no
PasswordAuthentication no
KbdInteractiveAuthentication no
AllowUsers brain
HostKey /etc/ssh/ssh_host_ed25519_key
EOF
install -d -m755 "$r/run/sshd"
chroot "$r" /usr/sbin/sshd -t
awk '{print "192.168.77.2",$1,$2}' "$r/etc/ssh/ssh_host_ed25519_key.pub" >brain_lab_hosts
install -m600 -o1000 -g1000 brain_lab_hosts "$home"/.ssh/brain_lab_hosts
echo brain >"$r/etc/hostname"
printf '127.0.0.1 localhost\n127.0.1.1 brain\n::1 localhost\n' >"$r/etc/hosts"
ln -sfn /usr/share/zoneinfo/Asia/Tokyo "$r/etc/localtime"
echo 'Asia/Tokyo' >"$r/etc/timezone"
: >"$r/etc/machine-id"
echo 'auto lo
iface lo inet loopback' >"$r/etc/network/interfaces"
install -m755 "$src/gadget.sh" "$r/usr/local/sbin/brain-usb"
install -m644 "$src/brain-usb.service" "$r/etc/systemd/system/"
ln -sfn ../brain-usb.service "$r/etc/systemd/system/multi-user.target.wants/brain-usb.service"
for unit in apt-daily.timer apt-daily-upgrade.timer; do
    ln -sfn /dev/null "$r/etc/systemd/system/$unit"
done
mkdir -p "$r/etc/systemd/journald.conf.d"
printf '[Journal]\nStorage=volatile\nRuntimeMaxUse=4M\n' >"$r/etc/systemd/journald.conf.d/limits.conf"
cat >"$r/etc/apt/apt.conf.d/90small" <<EOF
Acquire::Languages "none";
Acquire::ForceIPv4 "true";
Acquire::PDiffs "false";
APT::Install-Recommends "false";
APT::Keep-Downloaded-Packages "false";
EOF
cat >"$r/etc/apt/sources.list" <<EOF
deb https://deb.debian.org/debian trixie main
deb https://deb.debian.org/debian-security trixie-security main
EOF
cat >"$r/etc/fstab" <<EOF
/dev/mmcblk1p2 / ext4 defaults,noatime 0 1
/dev/mmcblk1p1 /boot vfat noauto,nosuid,nodev,noexec 0 0
/swapfile none swap sw,nofail 0 0
EOF
if [ ! -e "$r/swapfile" ]; then
    (umask 077; dd if=/dev/zero bs=1M count=192 status=none | tr '\000' '\001' >"$r/swapfile")
    mkswap "$r/swapfile"
fi
mkdir -p "$r/usr/lib/modules"
cp -a "$base/brain-firmware/stage/lib/modules/." "$r/usr/lib/modules/"
chroot "$r" apt-get clean
chroot "$r" dpkg --audit
chroot "$r" /usr/bin/apt --version
printf 'nameserver 192.168.77.1\n' >"$r/etc/resolv.conf"
