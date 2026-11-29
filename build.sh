#!/usr/bin/env bash

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT/engine"

CC="${CC:-arm-linux-gnueabi-gcc}"

command -v "$CC" >/dev/null

TMP="$(mktemp -d "$ROOT/engine/.build.XXXXXX")"
trap 'rm -rf "$TMP"' EXIT

echo "================================"
echo " KimDeck OS Build System"
echo "================================"

echo "[1/4] Compiling ARM executable"

"$CC" \
    -march=armv5te \
    -marm \
    -Os \
    -nostdlib \
    -static \
    -ffreestanding \
    -fno-builtin \
    -fno-stack-protector \
    -fno-tree-loop-distribute-patterns \
    -fno-pie \
    -no-pie \
    -Wl,-Ttext-segment=0x8000 \
    -Wl,-z,max-page-size=0x8000 \
    -o "$TMP/kimdeck" kimdeck.c

echo "[2/4] Applying legacy ARM ELF patches"

printf '\x61' | dd of="$TMP/kimdeck" \
    bs=1 seek=7 conv=notrunc status=none

printf '\x02\x00\x00\x00' | dd of="$TMP/kimdeck" \
    bs=1 seek=36 conv=notrunc status=none

echo "[3/4] Verifying executable"

test "$(od -An -tx1 -j7 -N1 "$TMP/kimdeck" \
    | tr -d ' \n')" = "61"

test "$(od -An -tx1 -j36 -N4 "$TMP/kimdeck" \
    | tr -d ' \n')" = "02000000"

echo "[4/4] Publishing build"

mv "$TMP/kimdeck" "$ROOT/engine/kimdeck"

echo
file "$ROOT/engine/kimdeck"
ls -lh "$ROOT/engine/kimdeck"
sha256sum "$ROOT/engine/kimdeck"

echo
echo "BUILD SUCCESSFUL"
