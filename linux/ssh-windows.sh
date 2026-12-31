#!/bin/sh
set -eu
exec ssh -i "$HOME/.ssh/brain_lab" -o IdentitiesOnly=yes -o ConnectTimeout=12 \
    -o UserKnownHostsFile="$HOME/.ssh/brain_lab_hosts" -o StrictHostKeyChecking=yes \
    -o HostKeyAlias=192.168.77.2 -o ExitOnForwardFailure=yes \
    -R 127.0.0.1:1080 brain@169.254.77.2 "$@"
