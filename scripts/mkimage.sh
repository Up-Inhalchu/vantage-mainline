#!/usr/bin/env bash
# Pack mainline Image + initramfs + DTB into boot/vendor_boot images.
# Usage: ./scripts/mkimage.sh <Image> <alor-vantage.dtb> [boot_ramdisk]
set -euo pipefail

HERE=$(cd "$(dirname "$0")/.." && pwd)
KERNEL=${1:?usage: $0 Image alor-vantage.dtb [boot_ramdisk]}
DTB=${2:?usage: $0 Image alor-vantage.dtb [boot_ramdisk]}
RAMDISK=${3:-$HERE/out/initramfs.cpio.gz}
OUT=$HERE/out
CMDLINE="console=ttyMSM0,115200n8 earlycon"
[ -n "${DIAG:-}" ] && CMDLINE="$CMDLINE hr.diag=1"
[ -n "${PANIC:-}" ] && CMDLINE="$CMDLINE hr.panic=1 panic=10"
[ -n "${EXTRA_CMDLINE:-}" ] && CMDLINE="$CMDLINE $EXTRA_CMDLINE"

mkdir -p "$OUT"

python3 "$HERE/scripts/bootimg.py" pack-boot \
	--kernel "$KERNEL" \
	--ramdisk "$RAMDISK" \
	--cmdline "$CMDLINE" \
	-o "$OUT/boot.img"

# Keep the stock vendor ramdisk so the vendor_boot stays as close to the
# stock image as possible; only the DTB is replaced.
VENDOR_RAMDISK=
if [ -n "${STOCK_VENDOR_BOOT:-}" ]; then
	STOCK_DIR=$(mktemp -d)
	trap 'rm -rf "$STOCK_DIR"' EXIT
	python3 "$HERE/scripts/bootimg.py" unpack "$STOCK_VENDOR_BOOT" "$STOCK_DIR"
	VENDOR_RAMDISK="--ramdisk $STOCK_DIR/vendor_ramdisk"
	BOOTCONFIG="--bootconfig $STOCK_DIR/bootconfig"
fi

python3 "$HERE/scripts/bootimg.py" pack-vendor \
	--dtb "$DTB" $VENDOR_RAMDISK ${BOOTCONFIG:-} \
	--cmdline "console=ttyMSM0,115200n8 earlycon" \
	-o "$OUT/vendor_boot.img"

echo "== images =="
ls -la "$OUT"
