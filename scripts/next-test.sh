#!/usr/bin/env bash
# One test round against the phone: boot a kernel with fastboot (no flash),
# wait for Android, pull the kernel log from pstore and summarise it.
#
# Usage: ./scripts/next-test.sh [image] [adb-serial]
#   image       default: out/boot-stockdtb-rsc.img
#   adb-serial  e.g. 192.168.10.108:38011 (wireless) or ZY22MFX4DZ (USB)
#
# Requirements: phone in fastboot (USB), adb reachable after reboot.
set -euo pipefail

HERE=$(cd "$(dirname "$0")/.." && pwd)
IMG=${1:-$HERE/out/boot-stockdtb-rsc.img}
SERIAL=${2:-}
FASTBOOT=${FASTBOOT:-fastboot}
ADB=${ADB:-adb}
OUT=${OUT:-$HERE/out/pstore-$(date +%Y%m%d-%H%M%S)}

[ -f "$IMG" ] || { echo "missing $IMG"; exit 1; }

adb_cmd() {
	if [ -n "$SERIAL" ]; then
		$ADB -s "$SERIAL" "$@"
	else
		$ADB "$@"
	fi
}

echo "== fastboot devices =="
$FASTBOOT devices
echo "== booting $(basename "$IMG") (no flash) =="
$FASTBOOT boot "$IMG"

echo "== waiting for adb (Android) =="
for i in $(seq 1 60); do
	if adb_cmd shell true >/dev/null 2>&1; then
		break
	fi
	sleep 5
done

echo "== pulling pstore =="
mkdir -p "$OUT"
for f in $(adb_cmd shell 'su -c "ls /sys/fs/pstore"' 2>/dev/null | tr -d '\r'); do
	adb_cmd shell "su -c 'cat /sys/fs/pstore/$f'" > "$OUT/$f" 2>/dev/null || true
done

ls -la "$OUT"
echo
for f in "$OUT"/*; do
	[ -s "$f" ] || continue
	echo "===== $(basename "$f") ====="
	"$HERE/scripts/pstore_report.sh" "$f"
done
