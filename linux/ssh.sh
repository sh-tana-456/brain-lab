#!/bin/sh
set -eu
exec ssh -i "$HOME/.ssh/brain_lab" -o IdentitiesOnly=yes -o ConnectTimeout=10 \
    -o UserKnownHostsFile="$HOME/.ssh/brain_lab_hosts" -o StrictHostKeyChecking=yes \
    brain@192.168.77.2 "$@"
