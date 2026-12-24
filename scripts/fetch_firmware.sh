#!/usr/bin/env bash
# Pull the GPU/adreno firmware of this phone out of the stock firmware zip.
#
# Usage: ./scripts/fetch_firmware.sh <stock-firmware.zip> [outdir]
#
# The vendor partition lives inside super.img_sparsechunk.N in the zip.
# This script extracts the chunks, reads the vendor partition in place and
# copies the files the mainline adreno driver asks for (see
# drivers/gpu/drm/msm/adreno/a8xx_catalog.c, gen80900_*).
set -euo pipefail

if [ "${1:-}" = "--from-device" ]; then
	OUT=${2:-$PWD/firmware}
	ADB=${ADB:-adb}
	mkdir -p "$OUT"
	echo "== pulling firmware from the running device (OEM-signed copies) =="
	for f in gen80900_gmu.bin gen80900_sqe.fw gen80900_aqe.fw gen80900_zap.mbn; do
		# /vendor/firmware carries a test-signed zap shader that the
		# production TZ rejects (PAS init returns -EINVAL). The modem
		# firmware_mnt mount has the OEM-signed copy Android uses.
		if $ADB pull "/vendor/firmware_mnt/image/$f" "$OUT/$f" 2>/dev/null ||
		   $ADB pull "/vendor/firmware/$f" "$OUT/$f"; then
			echo "  $f"
		fi
	done
	ls -la "$OUT"
	exit 0
fi

ZIP=${1:?usage: $0 <stock-firmware.zip> [outdir] | --from-device [outdir]}
OUT=${2:-$PWD/firmware}
HERE=$(cd "$(dirname "$0")/.." && pwd)
# The super chunks are ~17 GB, so work next to the zip (real filesystem),
# not in /tmp, which is a small tmpfs on many systems.
WORK=${WORKDIR:-$(dirname "$(readlink -f "$ZIP")")/.fw-work}
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

WANT="gen80900_gmu.bin gen80900_sqe.fw gen80900_aqe.fw gen80900_zap.mbn"

echo "== extracting super chunks =="
unzip -j -o "$ZIP" 'super.img_sparsechunk.*' -d "$WORK" >/dev/null

echo "== extracting vendor partition =="
python3 "$HERE/scripts/super_extract.py" extract vendor_a "$WORK/vendor.img" "$WORK"/super.img_sparsechunk.* >/dev/null

mkdir -p "$OUT"

echo "== copying firmware =="
tmp=$(mktemp -d)
trap 'rm -rf "$WORK" "$tmp"' EXIT

# Walk the EROFS tree for the wanted names. Prefer the OEM-signed
# firmware_mnt/image copy of the zap shader over the test-signed
# /vendor/firmware copy, which the production TZ rejects.
find_in_vendor() {
	local name=$1
	local dirs
	for d in /vendor/firmware_mnt/image /firmware /vendor/firmware /vendor/etc/firmware; do
		if python3 "$HERE/scripts/erofs_extract.py" extract "$WORK/vendor.img" "$d/$name" \
			"$OUT/$name" 2>/dev/null; then
			echo "  found $d/$name"
			return 0
		fi
	done
	return 1
}

found=0
for f in $WANT; do
	find_in_vendor "$f" && found=$((found + 1))
done

echo "== $found file(s) in $OUT =="
ls -la "$OUT"
if [ "$found" -eq 0 ]; then
	echo "Nothing matched; list the vendor firmware directory with:" >&2
	echo "  python3 $HERE/scripts/erofs_extract.py list $WORK/vendor.img /vendor/firmware_mnt/image" >&2
	exit 1
fi
