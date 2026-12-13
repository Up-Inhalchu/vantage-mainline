#!/usr/bin/env bash
# Zero-flash boot test of the mainline kernel on vantage.
#
# Usage: ./scripts/boottest.sh [boot.img]
#
# 1. checks the device is in fastboot
# 2. boots the image with `fastboot boot` (nothing is written)
# 3. after the phone reboots, pstore logs can be pulled with
#    ./scripts/fetch_pstore.sh
set -euo pipefail

HERE=$(cd "$(dirname "$0")/.." && pwd)
IMG=${1:-$HERE/out/boot.img}
FASTBOOT=${FASTBOOT:-fastboot}

[ -f "$IMG" ] || { echo "missing $IMG (run scripts/mkimage.sh first)"; exit 1; }

echo "== fastboot devices =="
$FASTBOOT devices

echo "== booting $IMG (no flash) =="
$FASTBOOT boot "$IMG"
