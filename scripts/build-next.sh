#!/usr/bin/env bash
# Build a linux-next kernel for the Motorola Signature (vantage).
#
# Usage: ./scripts/build-next.sh /path/to/linux-next
#
# This is the hardware bring-up line (upstream Molokai support). The PDS
# scheduler is not applied here: the PRJC patch targets the 7.4 tree.
set -euo pipefail

KERNEL=${1:?usage: $0 /path/to/linux-next}
HERE=$(cd "$(dirname "$0")/.." && pwd)
cd "$KERNEL"

echo "== arm64 defconfig + vantage options =="
make ARCH=arm64 LLVM=1 defconfig

./scripts/config --file .config \
	--set-str LOCALVERSION "-halcyon_rain-aarch64-r1" \
	--disable LOCALVERSION_AUTO \
	--disable ARCH_MICROCHIP --disable ARCH_NXP --disable ARCH_LAYERSCAPE \
	--disable ARCH_MXC --disable ARCH_MA35 --disable ARCH_REALTEK \
	--disable ARCH_INTEL_SOCFPGA --disable ARCH_SOPHGO --disable ARCH_SPRD \
	--disable ARCH_THUNDER2 --disable ARCH_UNIPHIER --disable ARCH_VISCONTI \
	--enable PINCTRL_MOLOKAI \
	--enable CLK_KAANAPALI_GCC --enable CLK_KAANAPALI_GPUCC \
	--enable CLK_KAANAPALI_DISPCC --enable CLK_KAANAPALI_TCSRCC \
	--enable QCOM_CLK_RPMH \
	--enable SCSI_UFS_QCOM --enable PHY_QCOM_QMP_UFS \
	--enable SERIAL_QCOM_GENI --enable SERIAL_QCOM_GENI_CONSOLE \
	--enable USB_DWC3_QCOM --enable PHY_QCOM_QMP_COMBO \
	--enable PHY_QCOM_M31_EUSB --enable PHY_QCOM_EUSB2_REPEATER \
	--enable REGULATOR_QCOM_RPMH --enable QCOM_RPMH \
	--enable QCOM_COMMAND_DB --enable SPMI_MSM_PMIC_ARB \
	--enable PSTORE_RAM --enable PSTORE_CONSOLE \
	--enable DRM_MSM \
	--enable INPUT_PM8941_PWRKEY --enable RTC_DRV_PM8XXX

make ARCH=arm64 LLVM=1 olddefconfig

echo "== building Image + dtbs =="
make ARCH=arm64 LLVM=1 -j"$(nproc)" Image dtbs

echo "== done =="
echo "Image: $KERNEL/arch/arm64/boot/Image"
echo "DTB:   $KERNEL/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb"
