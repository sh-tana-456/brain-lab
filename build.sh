#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")"

usage() {
    echo "Usage: ./build.sh [--clean] [--internal | --sd [D:]] [--dry-run]"
    echo "--internal builds the Windows CE launcher in build/BrainLILO/."
    echo "Build firmware only. --sd copies only edsa3exe.bin (WSL)."
}

drive=
internal=0
dry=0
while (( $# )); do
    case "$1" in
        --internal) internal=1 ;;
        --sd)
            drive=D
            if [[ ${2:-} =~ ^[a-zA-Z]:?$ ]]; then
                drive=${2%:}
                shift
            fi ;;
        --clean) export CLEAN=1 ;;
        --dry-run) dry=1 ;;
        -h|--help) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
    shift
done
if (( internal )); then
    if [[ -n $drive || $dry == 1 ]]; then
        echo "--internal cannot be combined with --sd or --dry-run" >&2
        exit 2
    fi
    exec make internal
fi
if [[ -z $drive && $dry == 1 ]]; then
    echo "--dry-run requires --sd" >&2
    exit 2
fi
if [[ -n $drive ]]; then
    command -v powershell.exe >/dev/null && command -v wslpath >/dev/null ||
        { echo "--sd requires WSL with Windows interop" >&2; exit 1; }
fi

make firmware
[[ -n $drive ]] || exit 0
source firmware/board/target.sh
# Windows owns the card reader. No sudo or /mnt/d mount is required.
BRAIN_DRIVE=$drive BRAIN_DRY=$dry BRAIN_SRC="$(pwd -P)/build/$OUTPUT" \
WSLENV="BRAIN_DRIVE:BRAIN_DRY:BRAIN_SRC/p${WSLENV:+:$WSLENV}" \
powershell.exe -NoProfile -NonInteractive -Command '
$ErrorActionPreference = "Stop"
function Get-BrainHash($path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        return [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($path))).Replace("-","")
    } finally { $sha.Dispose() }
}
$drive = $env:BRAIN_DRIVE
$src = $env:BRAIN_SRC
$vol = Get-Volume -DriveLetter $drive
$disk = Get-Partition -DriveLetter $drive | Get-Disk
if (!$vol -or !$disk -or @($disk).Count -ne 1) { throw "No unique SD target found" }
if ($disk.IsBoot -or $disk.IsSystem -or $disk.IsReadOnly -or
    $vol.DriveType -ne "Removable" -or $vol.FileSystem -notin @("FAT","FAT32")) {
    throw "Expected a writable removable FAT/FAT32 card on ${drive}:"
}
$root = "${drive}:\"
$dst = Join-Path $root "edsa3exe.bin"
if ($vol.FileSystemLabel -ne "BOOT" -and !(Test-Path -LiteralPath $dst -PathType Leaf)) {
    throw "Expected a BOOT volume or an existing edsa3exe.bin"
}
$hash = (Get-BrainHash $src)
Write-Host "Target: $dst ($($vol.FileSystemLabel), $($vol.FileSystem))"
if ($env:BRAIN_DRY -eq "1") {
    Write-Host "Dry run: no SD files changed."
    exit 0
}
if ((Test-Path -LiteralPath $dst -PathType Leaf) -and (Get-BrainHash $dst) -eq $hash) {
    Write-Host "Already verified: $dst SHA256 $hash"
    exit 0
}
$tmp = Join-Path $root ([IO.Path]::GetRandomFileName())
try {
    [IO.File]::Copy($src, $tmp, $false)
    if ((Get-BrainHash $tmp) -ne $hash) { throw "Staging failed" }
    if (Test-Path -LiteralPath $dst -PathType Leaf) {
        $backup = Join-Path (Split-Path $src) "previous-edsa3exe.bin"
        [IO.File]::Copy($dst, $backup, $true)
        if ((Get-BrainHash $backup) -ne (Get-BrainHash $dst)) {
            throw "Backup verification failed"
        }
    }
    Move-Item -LiteralPath $tmp -Destination $dst -Force
    if ((Get-BrainHash $dst) -ne $hash) { throw "SD verification failed" }
    Write-Host "Verified: $dst SHA256 $hash"
} finally {
    if (Test-Path -LiteralPath $tmp -PathType Leaf) { Remove-Item -LiteralPath $tmp }
}
'
