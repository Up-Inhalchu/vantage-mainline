#!/usr/bin/env bash
# Self-test for the repository tooling. No phone, no kernel build needed.
#
# Usage: ./scripts/selftest.sh [built-kernel-tree]
set -euo pipefail

HERE=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fail=0

ok() { printf 'ok   %s\n' "$1"; }
bad() { printf 'FAIL %s\n' "$1"; fail=1; }

echo "== shell scripts =="
for f in "$HERE"/scripts/*.sh; do
	bash -n "$f" && ok "syntax $(basename "$f")" || bad "syntax $(basename "$f")"
done

echo "== python tools =="
python3 -m py_compile "$HERE"/scripts/*.py && ok "py_compile" || bad "py_compile"

echo "== boot.img pack/unpack round trip =="
head -c 100000 /dev/urandom > "$TMP/kernel"
head -c 50000 /dev/urandom > "$TMP/ramdisk"
python3 "$HERE/scripts/bootimg.py" pack-boot --kernel "$TMP/kernel" \
	--ramdisk "$TMP/ramdisk" --cmdline "console=ttyMSM0" -o "$TMP/boot.img" >/dev/null
python3 "$HERE/scripts/bootimg.py" unpack "$TMP/boot.img" "$TMP/out" >/dev/null
cmp -s "$TMP/kernel" "$TMP/out/kernel" && ok "kernel survives" || bad "kernel survives"
cmp -s "$TMP/ramdisk" "$TMP/out/ramdisk" && ok "ramdisk survives" || bad "ramdisk survives"

echo "== vendor_boot pack/unpack round trip =="
python3 "$HERE/scripts/bootimg.py" unpack "$HERE"/../fw_vantage/vendor_boot.img "$TMP/vb" >/dev/null 2>&1 || true
if [ -f "$TMP/vb/dtb" ]; then
	python3 "$HERE/scripts/bootimg.py" pack-vendor --ramdisk "$TMP/vb/vendor_ramdisk" \
		--dtb "$TMP/vb/dtb" --bootconfig "$TMP/vb/bootconfig" -o "$TMP/vendor_boot.img" >/dev/null
	python3 "$HERE/scripts/bootimg.py" unpack "$TMP/vendor_boot.img" "$TMP/vb2" >/dev/null
	cmp -s "$TMP/vb/dtb" "$TMP/vb2/dtb" && ok "dtb survives" || bad "dtb survives"
else
	echo "skip vendor_boot (no stock image at ../fw_vantage)"
fi

echo "== super sparse reader =="
python3 - "$TMP" <<'PY'
import struct, sys, os
d = sys.argv[1]
blk, nb = 4096, 4
chunk = b'\x5a' * blk
with open(os.path.join(d, "chunk0"), "wb") as f:
    f.write(struct.pack("<IHHHHIIII", 0xED26FF3A, 1, 0, 28, 12, blk, nb, 1, 0))
    f.write(struct.pack("<HHII", 0xCAC1, 0, nb, 12 + nb * blk))
    f.write(chunk * nb)
PY
python3 - "$TMP" <<'PY'
import importlib.util, sys
d = sys.argv[1]
spec = importlib.util.spec_from_file_location("se", "scripts/super_extract.py")
se = importlib.util.module_from_spec(spec)
spec.loader.exec_module(se)
img = se.SparseImage([d + "/chunk0"])
assert img.read(0, 16) == b'\x5a' * 16
assert img.read(4096 * 3, 4096) == b'\x5a' * 4096
print("ok   sparse read")
PY

echo "== device tree vs drivers =="
if [ $# -ge 1 ] && [ -f "$1/modules.builtin.modinfo" ]; then
	DTC="$1/scripts/dtc/dtc" python3 "$HERE/scripts/check_dtb_drivers.py" \
		"$1/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb" \
		"$1/modules.builtin.modinfo" "$1/arch/arm64/boot/Image" | head -1
else
	echo "skip (no built tree given)"
fi

echo
[ "$fail" -eq 0 ] && echo "selftest: PASS" || { echo "selftest: FAIL"; exit 1; }
