# Shared by the optional rootfs tools. Run with sudo from your WSL account.
owner=${BRAIN_USER:-${SUDO_USER:-$(id -un)}}
home=$(getent passwd "$owner" | cut -d: -f6)
base=${BRAIN_WORKSPACE:-$home/Dev/Linux}
lab=$(cd "$(dirname "$0")/.." && pwd)
cd "$base/brain-mini"
