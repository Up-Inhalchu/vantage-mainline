#!/usr/bin/env bash
# Pull the ramoops/pstore logs left by the last mainline boot.
#
# Usage: ./scripts/fetch_pstore.sh   (phone booted into Android, adb on)
set -euo pipefail

ADB=${ADB:-adb}

echo "== waiting for adb =="
$ADB wait-for-device

echo "== pstore files =="
$ADB shell 'su -c "ls -la /sys/fs/pstore"' || true

OUT=${1:-pstore-$(date +%Y%m%d-%H%M%S)}
mkdir -p "$OUT"

for f in $($ADB shell 'su -c "ls /sys/fs/pstore"' | tr -d '\r'); do
	echo "== pulling $f =="
	$ADB shell "su -c 'cat /sys/fs/pstore/$f'" > "$OUT/$f" || true
done

echo "== saved in $OUT =="
ls -la "$OUT"
