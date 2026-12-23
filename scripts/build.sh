#!/usr/bin/env bash
# Build the vantage mainline bring-up kernel (Linux 7.4 final + PRJC/PDS +
# SukiSU Nova v3.0.0 built-in).
#
# Usage: ./scripts/build.sh /path/to/linux-7.4 [rN]
#        BRINGUP=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
#            ./scripts/build.sh /path/to/linux-7.4 r1
#        SKIP_PRJC=1 ./scripts/build.sh /path/to/linux-7.4 r1
set -euo pipefail

KERNEL=${1:?usage: $0 /path/to/linux-7.4 [rN]}
REV=${2:-}
HERE=$(cd "$(dirname "$0")/.." && pwd)
cd "$KERNEL"

if [ -n "${SKIP_PRJC:-}" ]; then
	echo "== SKIP_PRJC: building without the CachyOS PRJC/PDS scheduler =="
else
	echo "== applying CachyOS PRJC 7.4 patch (reject allowed) =="
	git apply --reject --whitespace=nowarn "$HERE/patches/0001-prjc-cachy.patch" 2>/dev/null || \
		patch -p1 --forward < "$HERE/patches/0001-prjc-cachy.patch" || true
	nrej=$(find . -name '*.rej' | wc -l)
	if [ "$nrej" -ne 0 ]; then
		echo "NOTE: $nrej reject(s) from the base PRJC patch:"
		find . -name '*.rej'
	fi

	echo "== installing merged PRJC/PDS scheduler files =="
	(cd "$HERE/patches/prjc-merged-sched" && \
		find . -type f ! -name README -exec install -D {} "$KERNEL/{}" \;)
	# Merged files supersede the rejected scheduler hunks; drop their .rej files.
	(cd "$HERE/patches/prjc-merged-sched" && \
		find . -type f ! -name README -print) | while read -r rel; do
		rm -f "$KERNEL/$rel.rej"
	done
fi

echo "== overlaying vantage DTS/drivers and SukiSU Nova v3.0.0 =="
cp -a "$HERE/overlay/." .

echo "== applying kaanapali DSI1 patch =="
patch -p1 --forward < "$HERE/patches/0002-kaanapali-dsi1.patch" || true

echo "== applying panic_after dead-man switch (0005) =="
if grep -q panic_after_secs kernel/panic.c; then
	echo "   already applied"
else
	patch -p1 --forward < "$HERE/patches/0005-panic-after.patch"
fi

if [ -n "${BRINGUP:-}" ]; then
	echo "== applying early pstore/ramoops probe (0006, bring-up) =="
	if grep -q 'pure_initcall(ramoops_init)' fs/pstore/ram.c; then
		echo "   already applied"
	else
		patch -p1 --forward < "$HERE/patches/0006-pstore-ram-early-init.patch"
	fi
fi

echo "== installing vantage defconfig =="
cp "${CONFIG_FILE:-$HERE/configs/vantage_defconfig}" arch/arm64/configs/vantage_defconfig
if [ -n "$REV" ]; then
	sed -i "s/^CONFIG_LOCALVERSION=.*/CONFIG_LOCALVERSION=\"-halcyon_rain-aarch64-$REV\"/" \
		arch/arm64/configs/vantage_defconfig
fi

echo "== building =="
make ARCH=arm64 LLVM=1 vantage_defconfig

for dtb in alor-vantage kaanapali-motorola-vantage; do
	grep -q "$dtb.dtb" arch/arm64/boot/dts/qcom/Makefile || \
		printf 'dtb-$(CONFIG_ARCH_QCOM) += %s.dtb\n' "$dtb" \
			>> arch/arm64/boot/dts/qcom/Makefile
done

make ARCH=arm64 LLVM=1 -j"$(nproc)" Image dtbs

echo "== done: $KERNEL/arch/arm64/boot/Image =="
echo "== dtb:  $KERNEL/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb =="
