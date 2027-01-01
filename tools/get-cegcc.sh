#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cd build
version=2026-04-14-154823
case $(uname -m) in
    x86_64) hash=3bcc5728ba1cc9c4d8cfabaed5c55650e0eacf2c3cf2b620d5739e99293ebb63 ;;
    aarch64) hash=84a3ceec326e771968eaa8142bb795ca7eb3748d24d73adcc8ab401ad88ab904 ;;
    *) echo 'No bundled CeGCC for this architecture. Set CEGCC_PREFIX.' >&2; exit 1 ;;
esac
archive=cegcc-$(uname -m)-$version.zip
check() { echo "$hash  cegcc.zip" | sha256sum --check --status; }
if ! check 2>/dev/null; then
    curl -fSL --retry 2 "https://github.com/brain-hackers/cegcc-build/releases/download/$version/$archive" -o cegcc.zip
    check || { echo 'CeGCC checksum mismatch' >&2; exit 1; }
fi
if [[ ! -e cegcc ]]; then
    unzip -q cegcc.zip
fi
cegcc/bin/arm-mingw32ce-g++ --version
