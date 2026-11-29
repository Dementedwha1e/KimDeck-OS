#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

MODE=deploy

if [ "${1:-}" = "--verify" ]; then
    MODE=verify
    shift
fi

SD="${1:-/media/matt/disk}"
SYS="$SD/KimDeck/system"

fail()
{
    echo "ERROR: $*" >&2
    exit 1
}

trap '
    RC=$?
    if [ "$RC" -ne 0 ]; then
        echo "DEPLOYMENT OR VERIFICATION STOPPED."
        echo "Do not boot KimDeck until checked."
    fi
' EXIT

echo "================================"
echo " KimDeck OS Deployment System"
echo "================================"

mountpoint -q "$SD" ||
    fail "SD card is not mounted."

DEVICE="$(findmnt -n -o SOURCE --mountpoint "$SD")"

test -b "$DEVICE" ||
    fail "Invalid block device."

check_mount()
{
    mountpoint -q "$SD" ||
        fail "SD mount disappeared."

    test "$(findmnt -n -o SOURCE --mountpoint "$SD")" \
        = "$DEVICE" ||
        fail "SD device changed."

    test "$(findmnt -n -o FSTYPE --mountpoint "$SD")" \
        = "vfat" ||
        fail "Expected FAT filesystem."

    OPTIONS="$(findmnt -n -o OPTIONS --mountpoint "$SD")"

    case ",$OPTIONS," in
        *,rw,*) ;;
        *) fail "SD filesystem is read-only." ;;
    esac

    test -f "$SD/A254/c0pyme" ||
        fail "KimDeck boot hook missing."

    test -f "$SYS/kimdeck" ||
        fail "Primary executable missing."

    test -f "$SYS/supervisor.sh" ||
        fail "Supervisor missing."
}

check_filesystem()
{
    test -b "$DEVICE" ||
        fail "SD device unavailable."

    if findmnt -rn -S "$DEVICE" >/dev/null; then
        fail "Filesystem still mounted."
    fi

    echo "Inspecting FAT filesystem..."

    sudo fsck.fat -n -v "$DEVICE" ||
        fail "Filesystem inspection failed. No repairs attempted."
}

verify_files()
{
    check_mount

    cmp "$ROOT/engine/kimdeck" "$SYS/kimdeck"
    cmp "$ROOT/engine/supervisor.sh" "$SYS/supervisor.sh"

    sha256sum \
        "$ROOT/engine/kimdeck" \
        "$SYS/kimdeck"

    echo "Executable and supervisor match."
}

check_mount

echo "SD device: $DEVICE"
echo "Mount: $SD"

sudo -v

# Verification after physical reconnection.

if [ "$MODE" = verify ]; then

    echo "=== Persistent deployment verification ==="

    verify_files

    udisksctl unmount -b "$DEVICE"

    check_filesystem

    echo
    echo "PERSISTENT DEPLOYMENT VERIFIED"
    echo "SD card ready for removal."

    exit 0
fi

echo "[1/9] Checking filesystem health"

sync -f "$SD"

udisksctl unmount -b "$DEVICE"

check_filesystem

udisksctl mount -b "$DEVICE"

SD="$(findmnt -n -o TARGET -S "$DEVICE")"

test -n "$SD" ||
    fail "Unable to locate remounted SD."

SYS="$SD/KimDeck/system"

check_mount

echo "[2/9] Building KimDeck"

sh -n "$ROOT/engine/supervisor.sh"

"$ROOT/build.sh"

echo "[3/9] Validating executable"

python3 - "$ROOT/engine/kimdeck" <<'PY'
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()

def require(condition, message):
    if not condition:
        raise SystemExit("ELF validation failed: " + message)

require(52 <= len(data) <= 4194304, "file size")

require(
    data[:8] == b"\x7fELF\x01\x01\x01\x61",
    "legacy ARM ELF identification"
)

etype, machine = struct.unpack_from("<HH", data, 16)

require(etype == 2, "not executable")
require(machine == 40, "not ARM")

flags = struct.unpack_from("<I", data, 36)[0]

require(flags == 2, "incorrect legacy ARM flags")

phoff = struct.unpack_from("<I", data, 28)[0]
phsize, phnum = struct.unpack_from("<HH", data, 42)

require(phsize == 32, "program header size")
require(phnum > 0, "missing program headers")

require(
    phoff + phsize * phnum <= len(data),
    "truncated program header table"
)

loads = 0

for i in range(phnum):

    fields = struct.unpack_from(
        "<8I", data, phoff + i * phsize
    )

    ptype, offset, _, _, filesz, memsz, _, _ = fields

    if ptype == 1:

        loads += 1

        require(
            offset + filesz <= len(data),
            "truncated loadable segment"
        )

        require(filesz <= memsz, "invalid segment size")

require(loads > 0, "missing loadable segments")

print("ARM ELF VALIDATED")
PY

echo "[4/9] Checking available storage"

check_mount

AVAILABLE="$(df -B1 --output=avail "$SD" | tail -n 1)"

REQUIRED=$(( \
    $(stat -c %s "$ROOT/engine/kimdeck") + \
    $(stat -c %s "$ROOT/engine/supervisor.sh") + \
    1048576 \
))

(( AVAILABLE >= REQUIRED )) ||
    fail "Insufficient SD storage."

echo "[5/9] Backing up installed system"

mkdir -p "$HOME/KimDeck-Backups"

BACKUP="$(mktemp -d \
    "$HOME/KimDeck-Backups/deploy-$(date +%Y%m%d-%H%M%S)-XXXXXX")"

cp "$SYS/kimdeck" "$BACKUP/kimdeck"
cp "$SYS/supervisor.sh" "$BACKUP/supervisor.sh"

cmp "$SYS/kimdeck" "$BACKUP/kimdeck"

cmp "$SYS/supervisor.sh" "$BACKUP/supervisor.sh"

echo "Backup: $BACKUP"

echo "[6/9] Staging deployment"

check_mount

STAGED="$(mktemp "$SYS/.kimdeck.deploy.XXXXXX")"

STAGED_SUP="$(mktemp "$SYS/.supervisor.deploy.XXXXXX")"

cp "$ROOT/engine/kimdeck" "$STAGED"

cp "$ROOT/engine/supervisor.sh" "$STAGED_SUP"

sync "$STAGED" "$STAGED_SUP"

sync -f "$SD"

cmp "$ROOT/engine/kimdeck" "$STAGED"

cmp "$ROOT/engine/supervisor.sh" "$STAGED_SUP"

echo "[7/9] Installing staged files"

check_mount

mv "$STAGED_SUP" "$SYS/supervisor.sh"

sync -f "$SD"

cmp "$ROOT/engine/supervisor.sh" "$SYS/supervisor.sh"

check_mount

mv "$STAGED" "$SYS/kimdeck"

sync -f "$SD"

echo "[8/9] Verifying installed system"

verify_files

echo "[9/9] Unmounting and checking filesystem"

udisksctl unmount -b "$DEVICE"

check_filesystem

echo
echo "DEPLOYMENT SUCCESSFUL"
echo "Previous system: $BACKUP"
echo
echo "Disconnect and reconnect the SD card."
echo "Then run ./deploy.sh --verify"
echo "before booting KimDeck."
