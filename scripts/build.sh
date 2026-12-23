#!/usr/bin/env bash
# Build the vantage mainline bring-up kernel (Linux 7.4 final + PRJC/PDS).
#
# Usage: ./scripts/build.sh /path/to/linux-7.4 [rN]
#        BRINGUP=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
#            ./scripts/build.sh /path/to/linux-7.4 r1
#        BRINGUP=1 ZEROWRITE=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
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

echo "== overlaying vantage DTS, drivers and bring-up fixes =="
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

if [ -n "${ZEROWRITE:-}" ]; then
	echo "== embedding zero-write diagnostic initramfs (/hr_init) =="
	ZWDIR="$(pwd)/.zerowrite-initramfs"
	rm -rf "$ZWDIR"
	mkdir -p "$ZWDIR"
	zig cc -target aarch64-linux-musl -static -O2 \
		-o "$ZWDIR/hr_init" "$HERE/initramfs/init.c"
	cp "$HERE/initramfs/init.sh" "$ZWDIR/init.sh"
	chmod 0755 "$ZWDIR/hr_init"
	# Optional Adreno firmware (proprietary, kept outside the repo) so that
	# the GPU can probe from the built-in initramfs.
	fwdir="${GPU_FW_DIR:-$HERE/../fw_vantage/firmware}"
	for fw in gen80900_sqe.fw gen80900_gmu.bin gen80900_aqe.fw gen80900_zap.mbn; do
		[ -f "$fwdir/$fw" ] || continue
		mkdir -p "$ZWDIR/lib/firmware"
		cp "$fwdir/$fw" "$ZWDIR/lib/firmware/"
	done
	./scripts/config --file .config --set-str INITRAMFS_SOURCE "$ZWDIR"
	cmdline=$(sed -n 's/^CONFIG_CMDLINE="\(.*\)"$/\1/p' .config | head -n1)
	case " $cmdline " in
	*" rdinit="*) ;;
	*) ./scripts/config --file .config --set-str CMDLINE "$cmdline rdinit=/hr_init" ;;
	esac
	make ARCH=arm64 LLVM=1 olddefconfig
fi

for dtb in alor-vantage kaanapali-motorola-vantage; do
	grep -q "$dtb.dtb" arch/arm64/boot/dts/qcom/Makefile || \
		printf 'dtb-$(CONFIG_ARCH_QCOM) += %s.dtb\n' "$dtb" \
			>> arch/arm64/boot/dts/qcom/Makefile
done

make ARCH=arm64 LLVM=1 -j"$(nproc)" Image dtbs

if [ -n "${ZEROWRITE:-}" ]; then
	ZWOUT="$HERE/out/zero-write"
	mkdir -p "$ZWOUT"
	ramdisk="$ZWOUT/zero-write-initramfs.cpio.gz"
	(cd "$ZWDIR" && find . -print0 | cpio --null -o -H newc 2>/dev/null | gzip -9) > "$ramdisk"
	release=$(make -s ARCH=arm64 LLVM=1 kernelrelease | tail -n1)
	bootimg="$ZWOUT/boot-zerowrite-$release.img"
	python3 "$HERE/scripts/bootimg.py" pack-boot \
		--kernel arch/arm64/boot/Image \
		--ramdisk "$ramdisk" \
		--cmdline "console=tty0 rdinit=/hr_init" \
		-o "$bootimg"
	echo "== zero-write boot image: $bootimg =="
fi

echo "== done: $KERNEL/arch/arm64/boot/Image =="
echo "== dtb:  $KERNEL/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb =="
