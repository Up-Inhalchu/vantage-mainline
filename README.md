# vantage-mainline

Mainline Linux bring-up for the Motorola Signature `XT2603-1`
(`vantage`, Qualcomm **SM8845 / ALOR**).

Goal: Linux **7.4-rc6** + CachyOS **PRJC/PDS** scheduler, booting on this phone.

> **STATUS: NOT BOOTABLE. DO NOT FLASH.**
> The tree currently only produces a compilable arm64 `Image` plus a few
> ALOR drivers. UFS, USB, PMIC, display and the device tree are incomplete.
> Flashing it would only bootloop the phone.

## Progress

- [x] Linux 7.4-rc6 arm64 cross-build, `arch/arm64/boot/Image`
- [x] CachyOS PRJC 7.4 patch forward-ported to 7.4-rc6
      (two API differences fixed manually)
- [x] `CONFIG_SCHED_ALT=y`, `CONFIG_SCHED_PDS=y`
- [x] QCOM-only trimmed config: `configs/vantage_defconfig` (Image ~32MB)
- [x] Real DTBs extracted from the stock `vendor_boot.img` / `dtbo.img`
      (SoC `qcom,alor`, board `vantage`)
- [x] Official `vantage` DTS source imported from Motorola
      `kernel-devicetree` as the hardware reference
- [x] ALOR TLMM pinctrl driver compiled into the kernel
- [x] ALOR GCC clock driver compiled into the kernel
      (vdd-class currently stubbed)
- [x] ALOR UFS PHY compatible (`qcom,ufs-phy-qmp-v4-canoe`) added to the
      mainline QMP UFS PHY driver; Canoe calibration tables match
- [x] RPMh RSC / RPMh clock (`qcom,alor-rpmh-clk`) and SPMI PMIC arbiter
      (`qcom,canoe-spmi-pmic-arb`) aligned with mainline
- [x] GENI debug UART (`qcom,geni-debug-uart`) and generic UFS host
      (`qcom,ufshc`) already match mainline
- [ ] ALOR CAMCC (requires the vendor CRM/Taycan PLL framework; disabled)
- [x] ALOR interconnect: vendor `alor.c` node table + `qnoc-qos` QoS +
      multi-voter provider merged into the 7.4 ICC core
- [ ] UFS / UFS PHY device tree, clock names, regulators
- [ ] USB / DWC3 / QMP PHY
- [ ] PMIC (PMK8850 / PM8550 / PM8010 / PMR735D / PMIH010x)
- [ ] Display (downstream `sde-kms`, BOE ILI97680A 1264x2780)
- [ ] Touch, audio, camera, GPU
- [ ] Bootable boot.img / initramfs

> Reference only: Motorola `kernel-common` 6.12.58 is used to compare
> behavior and bindings. This project does **not** build the 6.12 vendor
> kernel; the deliverable is mainline 7.4.
>
> Upstream survey: `docs/UPSTREAM.md`. Linux 7.4 has the generic Qualcomm
> IP drivers but no ALOR SoC, no vantage board and no ILI97680A panel.

## Device facts

- Model: motorola signature, XT2603-1
- SoC: SM8845, vendor DT compatible `qcom,alor`
- Board: `vantage`, DTBO root compatible `qcom,alor-qrd`
- Stock kernel: 6.12.58-android16-6 (GKI)
- Stock system: Android 17, `A171SWVH.21-16-16-2`
- Display: BOE `ili97680A`, 1264x2780, DSC CMD
- Storage: UFS 512GB, controller `ufshc@1d84000`
- USB: `ssusb@a600000` / `dwc3@a600000`
- PMIC: PMK8850, PM8550, PM8550VE, PM8010, PMR735D, PMIH010x

## Build

Requirements: Linux 7.4-rc6 source tree, Clang/LLVM, make, bc, bison, flex,
pahole, lz4, zstd, cpio, rsync.

```bash
./scripts/build.sh /path/to/linux-7.4-rc6
```

The script:

1. applies `patches/0001-prjc-cachy-7.4.patch` (rejects allowed)
2. overlays the 7.4-rc6 scheduler fixes and ALOR drivers from `overlay/`
3. installs `configs/vantage_defconfig`
4. builds `arch/arm64/boot/Image`

## Layout

```text
patches/          original CachyOS PRJC 7.4 patch
overlay/          files to copy into the kernel tree (includes 7.4-rc6 fixes)
configs/          QCOM-only vantage_defconfig
dts/              vendor_boot.dtb / dtbo_0.dtb decompiled from stock firmware
vendor-drivers/   official ALOR driver sources (GCC/PINCTRL/ICC/CAMCC)
scripts/          build and DTB extraction tools
docs/PORTING.md   subsystem alignment matrix
docs/UPSTREAM.md  what Linus/upstream already provides (and what it does not)
docs/BOOT_TEST.md how to test the kernel without losing data
docs/GPU.md       GPU stack decision
```

## Safety

- This repository is for offline bring-up only.
- Do not build or flash a boot image until UFS, USB, PMIC and the device tree
  are complete and verified.
- The phone is still on stock Android + KernelSU; userdata has not been touched.
