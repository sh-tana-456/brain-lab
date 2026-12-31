#!/bin/sh
set -eu
g=/sys/kernel/config/usb_gadget/brain
if [ ! -d "$g" ]; then
    mkdir "$g"
    cd "$g"
    echo 0x1d6b > idVendor
    echo 0x0104 > idProduct
    echo 0x0200 > bcdUSB
    mkdir -p strings/0x409 configs/c.1/strings/0x409 functions/ncm.usb0
    echo BrainLab01 > strings/0x409/serialnumber
    echo Brain > strings/0x409/manufacturer
    echo "Brain USB Ethernet" > strings/0x409/product
    echo NCM > configs/c.1/strings/0x409/configuration
    echo 250 > configs/c.1/MaxPower
    echo 02:42:77:00:00:01 > functions/ncm.usb0/host_addr
    echo 02:42:77:00:00:02 > functions/ncm.usb0/dev_addr
    ln -s "$g/functions/ncm.usb0" configs/c.1/
fi
cd "$g"
if [ -z "$(cat UDC)" ]; then
    for i in $(seq 1 20); do
        set -- /sys/class/udc/*
        [ -e "$1" ] && break
        sleep 1
    done
    [ -e "$1" ] || { echo "USB device controller missing"; exit 1; }
    basename "$1" > UDC
fi
dev=$(cat functions/ncm.usb0/ifname)
ip link set "$dev" up
ip addr replace 192.168.77.2/24 dev "$dev"
ip addr replace 169.254.77.2/16 dev "$dev" scope link
ip route replace default via 192.168.77.1 dev "$dev"
