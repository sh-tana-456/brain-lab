#!/bin/bash
set -eu
[ "$(id -u)" = 0 ] || { echo "Run with sudo bash"; exit 1; }
modprobe cdc_ncm
modprobe vhci_hcd
dev=$(for f in /sys/class/net/*/address; do
    if grep -qi '^02:42:77:00:00:01$' "$f"; then basename "$(dirname "$f")"; fi
done)
[ -n "$dev" ] || { echo "Brain NCM not attached. Check usbipd list."; exit 1; }
out=$(ip -4 route show default | awk 'NR==1 {print $5}')
[ -n "$out" ] && [ "$dev" != "$out" ] || exit 1
rule() {
    local table=$1 chain=$2
    shift 2
    if [ "$mode" = down ]; then
        iptables -w -t "$table" -D "$chain" "$@" 2>/dev/null || true
    else
        iptables -w -t "$table" -C "$chain" "$@" 2>/dev/null ||
        iptables -w -t "$table" -I "$chain" 1 "$@"
    fi
}
mode=up
if [ "$#" -gt 0 ]; then mode=$1; fi
case "$mode" in
up)
    if ip route show 192.168.77.0/24 | grep -v "dev $dev " | grep -q .; then
        echo "Subnet conflict"; exit 1
    fi
    ip link set "$dev" up
    ip addr replace 192.168.77.1/24 dev "$dev"
    if [ "$(cat /proc/sys/net/ipv4/ip_forward)" != 1 ]; then
        echo "IPv4 forwarding is disabled"; exit 1
    fi
    systemctl stop brain-dns.service 2>/dev/null || true
    systemd-run --unit=brain-dns --collect /usr/sbin/dnsmasq --keep-in-foreground \
        --conf-file=/dev/null --bind-interfaces --except-interface=lo \
        --listen-address=192.168.77.1 --no-hosts --no-dhcp-interface="$dev"
    ;;
down) systemctl stop brain-dns.service 2>/dev/null || true ;;
*) exit 2 ;;
esac
rule filter FORWARD -i "$dev" -o "$out" -s 192.168.77.2/32 -j ACCEPT
rule filter FORWARD -i "$out" -o "$dev" -d 192.168.77.2/32 -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT
rule nat POSTROUTING -s 192.168.77.2/32 -o "$out" -j MASQUERADE
if [ "$mode" = down ]; then ip addr del 192.168.77.1/24 dev "$dev"; else ip -br addr show "$dev"; fi
