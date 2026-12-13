#!/usr/bin/env bash
# Build the ALOR/vantage bring-up initramfs.
# Usage: ./scripts/mkinitramfs.sh [output.cpio.gz]
set -euo pipefail

HERE=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-$HERE/out/initramfs.cpio.gz}
ROOT=$(mktemp -d)
trap 'rm -rf "$ROOT"' EXIT

mkdir -p "$ROOT"/{dev,proc,sys,tmp,bin,etc}
chmod 1777 "$ROOT/tmp"

echo "== compiling init (zig cc, aarch64-linux-musl, static) =="
zig cc -target aarch64-linux-musl -static -O2 \
	-o "$ROOT/init" "$HERE/initramfs/init.c"

cat > "$ROOT/init.sh" <<'EOF'
echo "-- ALOR/vantage bring-up --"
cat /proc/version
cat /proc/partitions
ls /dev
ls /sys/fs/pstore 2>/dev/null && cat /sys/fs/pstore/console-ramoops-0 2>/dev/null
EOF

echo "== packing $OUT =="
mkdir -p "$(dirname "$OUT")"
(cd "$ROOT" && find . -print0 | cpio --null -o -H newc 2>/dev/null | gzip -9) > "$OUT"
ls -la "$OUT"
