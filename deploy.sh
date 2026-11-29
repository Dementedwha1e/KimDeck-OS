#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"

SD="${1:-/media/matt/disk}"
SYS="$SD/KimDeck/system"

echo "================================"
echo " KimDeck OS Deployment System"
echo "================================"

echo "[1/7] Checking SD card"

mountpoint -q "$SD" || {
    echo "ERROR: SD card is not mounted."
    exit 1
}

test -f "$SD/A254/c0pyme"
test -f "$SYS/kimdeck"
test -f "$SYS/supervisor.sh"

DEVICE="$(findmnt -n -o SOURCE --mountpoint "$SD")"

test -b "$DEVICE"

echo "SD card: $DEVICE"
echo "Mount: $SD"

echo "[2/7] Building KimDeck"

sh -n "$ROOT/engine/supervisor.sh"

"$ROOT/build.sh"

echo "[3/7] Backing up current executable"

mountpoint -q "$SD"

test "$(findmnt -n -o SOURCE --mountpoint "$SD")" \
    = "$DEVICE"

mkdir -p "$HOME/KimDeck-Backups"

BACKUP="$(mktemp -d \
    "$HOME/KimDeck-Backups/deploy-$(date +%Y%m%d-%H%M%S)-XXXXXX")"

cp "$SYS/kimdeck" "$BACKUP/kimdeck"
cp "$SYS/supervisor.sh" "$BACKUP/supervisor.sh"

cmp "$SYS/supervisor.sh" "$BACKUP/supervisor.sh"

cmp "$SYS/kimdeck" "$BACKUP/kimdeck"

echo "[4/7] Staging new executable"

STAGED="$(mktemp "$SYS/.kimdeck.deploy.XXXXXX")"

STAGED_SUP=""

trap 'rm -f "$STAGED"; if [ -n "$STAGED_SUP" ]; then rm -f "$STAGED_SUP"; fi' EXIT

STAGED_SUP="$(mktemp "$SYS/.supervisor.deploy.XXXXXX")"

cp "$ROOT/engine/supervisor.sh" "$STAGED_SUP"

cmp "$ROOT/engine/supervisor.sh" "$STAGED_SUP"

cp "$ROOT/engine/kimdeck" "$STAGED"

cmp "$ROOT/engine/kimdeck" "$STAGED"

echo "[5/7] Installing executable"

mv "$STAGED_SUP" "$SYS/supervisor.sh"

sync

cmp "$ROOT/engine/supervisor.sh" "$SYS/supervisor.sh"

mv "$STAGED" "$SYS/kimdeck"

sync

echo "[6/7] Verifying deployment"

cmp "$ROOT/engine/kimdeck" "$SYS/kimdeck"

sha256sum "$SYS/kimdeck"

trap - EXIT

echo "[7/7] Safely unmounting SD card"

udisksctl unmount -b "$DEVICE"

echo
echo "DEPLOYMENT SUCCESSFUL"
echo "Previous executable: $BACKUP/kimdeck"
echo "Previous supervisor: $BACKUP/supervisor.sh"
echo "SD card ready for removal."
