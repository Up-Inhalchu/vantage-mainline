#!/usr/bin/env bash
# Sanity-check a built 7.4 tree against this repository.
#
# Usage: ./scripts/verify.sh /path/to/built/linux-tree
set -euo pipefail

KERNEL=${1:?usage: $0 /path/to/built/linux-tree}
HERE=$(cd "$(dirname "$0")/.." && pwd)
DTB=$KERNEL/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
IMAGE=$KERNEL/arch/arm64/boot/Image
DTC=${DTC:-$KERNEL/scripts/dtc/dtc}
fail=0

say() { printf '%-42s %s\n' "$1" "$2"; }
ok() { say "$1" "ok"; }
bad() { say "$1" "FAIL"; fail=1; }

echo "== kernel =="
[ -f "$IMAGE" ] && ok "Image exists" || bad "Image exists"
release=$(make -s -C "$KERNEL" ARCH=arm64 LLVM=1 kernelrelease 2>/dev/null | tail -1)
say "kernelrelease" "$release"
case "$release" in
*halcyon_rain-aarch64*) ok "local version" ;;
*) bad "local version (expected halcyon_rain-aarch64)" ;;
esac

echo
echo "== device tree =="
[ -f "$DTB" ] && ok "vantage DTB exists" || bad "vantage DTB exists"
if [ -f "$DTB" ]; then
	model=$("$DTC" -I dtb -O dts "$DTB" 2>/dev/null | grep -m1 'model =' || true)
	say "model" "${model#*model = }"
	[ -n "$(command -v "$DTC" || true)" ] || say "dtc" "not found, skipping checks"
fi

echo
echo "== drivers vs DTB =="
if [ -f "$DTB" ] && [ -f "$KERNEL/modules.builtin.modinfo" ]; then
	DTC="$DTC" python3 "$HERE/scripts/check_dtb_drivers.py" "$DTB" \
		"$KERNEL/modules.builtin.modinfo" "$IMAGE" | head -20
else
	say "checker" "missing inputs"
fi

echo
echo "== config =="
for opt in CONFIG_ARM64_FDT_HANDOFF CONFIG_PINCTRL_MOLOKAI \
	CONFIG_INTERCONNECT_QCOM_MOLOKAI CONFIG_CLK_KAANAPALI_GPUCC \
	CONFIG_DRM_MSM CONFIG_DRM_PANEL_BOE_ILI97680A CONFIG_PSTORE_RAM \
	CONFIG_SCHED_PDS CONFIG_KSU CONFIG_KPROBES CONFIG_TRACEPOINTS \
	CONFIG_SECURITY_SELINUX CONFIG_KALLSYMS_ALL; do
	if grep -q "^$opt=y" "$KERNEL/.config" 2>/dev/null; then
		ok "$opt"
	else
		bad "$opt"
	fi
done

echo
exit "$fail"
