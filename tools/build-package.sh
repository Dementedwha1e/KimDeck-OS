#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

fail()
{
    echo "ERROR: $*" >&2
    exit 1
}

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 RELEASE_ARCHIVE OUTPUT_DIRECTORY"
    exit 1
fi

ARCHIVE="$(realpath "$1")"
OUTPUT="$(realpath -m "$2")"

test -f "$ARCHIVE" ||
    fail "Recovery archive not found."

STABLE_HASH=5a8e7ac8817bc170de3e99005eee9bd2bbe56444e3e262a0fcc4937d64b4649b

VERSION=$(sed -n \
    's/^#define KIMDECK_VERSION "\(.*\)"$/\1/p' \
    "$ROOT/engine/version.h")

[[ "$VERSION" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?(-dev)?$ ]] ||
    fail "Invalid version."

echo "================================"
echo " KIMDECK PACKAGE BUILDER"
echo "================================"
echo "Version: $VERSION"

echo "[1/7] Build native engine"

sh -n "$ROOT/engine/startup.sh"
sh -n "$ROOT/engine/supervisor.sh"

"$ROOT/build.sh"

echo "[2/7] Create clean package"

mkdir -p "$OUTPUT"

PACKAGE=$(mktemp -d \
    "$OUTPUT/KimDeck-$VERSION-XXXXXX")

SD="$PACKAGE/sd-root"

mkdir -p \
    "$SD/A254" \
    "$SD/KimDeck/system" \
    "$SD/KimDeck/backups" \
    "$SD/KimDeck/apps" \
    "$SD/KimDeck/games" \
    "$SD/KimDeck/saves" \
    "$SD/KimDeck/updates" \
    "$SD/Documents/Books" \
    "$SD/Documents/Notes"

echo "[3/7] Install core system files"

install -m 755 \
    "$ROOT/engine/kimdeck" \
    "$SD/KimDeck/system/kimdeck"

install -m 755 \
    "$ROOT/engine/startup.sh" \
    "$SD/A254/c0pyme"

install -m 755 \
    "$ROOT/engine/supervisor.sh" \
    "$SD/KimDeck/system/supervisor.sh"

echo "[4/7] Extract verified recovery engine"

tar -xOf "$ARCHIVE" \
    ./KimDeck/system/kimdeck \
    > "$SD/KimDeck/system/kimdeck.previous"

printf '%s  %s\n' \
    "$STABLE_HASH" \
    "$SD/KimDeck/system/kimdeck.previous" \
    | sha256sum -c -

cp "$SD/KimDeck/system/kimdeck.previous" \
   "$SD/KimDeck/backups/kimdeck.manual"

chmod 755 \
    "$SD/KimDeck/system/kimdeck.previous" \
    "$SD/KimDeck/backups/kimdeck.manual"

echo "[5/7] Validate ARM executables"

python3 "$ROOT/tools/bootstrap_engine.py" \
    "$SD/KimDeck/system/kimdeck" \
    "$SD/KimDeck/system/kimdeck.previous" \
    "$SD/KimDeck/backups/kimdeck.manual"

echo "[6/7] Generate package metadata"

{
    echo "KimDeck OS $VERSION"
    echo "Developer: Dementedwha1e"
    echo "AI Development Assistant: ATLAS (ChatGPT)"
    echo "Recovery baseline: v0.9.5"
    echo "Build date: $(date -Is)"
    echo "Target: GD7200M / Unit 001"
    echo "Architecture: ARMv5TE"
    echo "Installation filesystem: FAT32"
    echo
    echo "Factory-device compatibility: UNVERIFIED"
    echo "Fresh-install hardware validation: REQUIRED"
    echo "Internal firmware modification: Not required by package"
} > "$PACKAGE/PACKAGE-INFO.txt"

(
    cd "$SD"

    find . -type f -print0 \
        | sort -z \
        | xargs -0 sha256sum \
        > "$PACKAGE/SHA256SUMS"
)

echo "[7/7] Verify package contents"

(
    cd "$SD"

    sha256sum -c "$PACKAGE/SHA256SUMS"
)

cmp "$SD/KimDeck/system/kimdeck.previous" \
    "$SD/KimDeck/backups/kimdeck.manual"

cmp "$ROOT/engine/kimdeck" \
    "$SD/KimDeck/system/kimdeck"

test "$(find "$SD" -type f | wc -l)" -eq 5

echo
echo "=== PACKAGE CONTENTS ==="

find "$PACKAGE" -printf '%P\n' | sort

echo
echo "=== PACKAGE FILE SIZE ==="

find "$PACKAGE" -type f -printf '%s\n' \
    | awk '{total+=$1} END {print total " bytes"}'

sync -f "$PACKAGE"

echo
echo "PACKAGE BUILD SUCCESSFUL"
echo "Package: $PACKAGE"

