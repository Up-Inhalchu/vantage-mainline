# Project status

Last updated: 2026-12-23 (Linux 7.4 final + PRJC/PDS + SukiSU Nova v3.0.0 built-in).

## Current state

- Daily phone: stock Android 17 (`A171SWVH.21-16-16-2`) + **SukiSU Nova
  v3.0.0** (`com.sukisu.nova`, bundled `init_boot` + `kernelsu.ko`), userdata
  intact. The current working `init_boot` is backed up as
  `fw_vantage/init_boot_working_20261223.img` (`sha256 a26e948e…`).
- Mainline target is **Linux v7.4 final** (`tag v7.4`, commit
  `87b69755cfd30f028f8f8822a7f1ea88036f7d88`, official tarball
  `linux-7.4.tar.xz`). 7.4-rc7 + PRJC/PDS reached the initramfs `vantage#`
  shell on hardware; the 7.4 final build is offline-verified but not yet
  booted on the phone.
- Clean-room build from pristine `linux-7.4.tar.xz` with the bring-up config
  succeeds: `Image` + `dtbs`, `7.4.0-halcyon_rain-aarch64-r1`, 175 enabled
  DT nodes with 0 missing drivers.
- USB ACM console works on the host as `/dev/ttyACM0` (`1d6b:0104`); the
  initramfs configures the gadget in peripheral mode.
- The simple-framebuffer console is active on the phone screen
  (`console=tty0`, `fbcon=map:0`).
- UFS attaches all six LUNs (`sda`–`sdf`); the 466,155,500-block `sde37`
  partition is the userdata-sized partition. Nothing is mounted or written
  by the bring-up initramfs.
- `pinctrl-molokai` binds and registers the GPIO chip. The committed
  bring-up workaround deliberately skips the GPIO IRQ domain. The later
  minimal-IRQ test (`np = NULL`, skip PDC wakeup-parent) registered
  `gpio-keys` and UFS but rebooted after ~16.5 s; cause not isolated, so the
  deliverable keeps the no-IRQ baseline.
- SMMU pinned/handoff support (`qcom,handoff-smrs`, pinned SMR/S2CR and
  context-bank reservation) is in `overlay/drivers/iommu/arm/arm-smmu/`, but
  the SMMU is still bypassed at boot with `initcall_blacklist=arm_smmu_init`.
  Without that workaround, programming S2CR index 11 aborts; the vendor
  `moto-kernel` tree contains the QSMMU v500/TBU implementation that still
  needs to be ported.
- The 2026-12-15 black-screen incident was traced to other corrupted
  partitions, not `init_boot`; the phone was recovered by offline
  partition-table-aligned flashing and userdata stayed intact. Keep the
  offline UFS/partition-table recovery path ready before any further
  `init_boot` writes or mainline boot tests.

## SukiSU Nova v3.0.0 on mainline 7.4

- Source: SukiSU-Nova v3.0.0 `kernel/` + `uapi/` headers, placed under
  `overlay/drivers/kernelsu/`; wired through `overlay/drivers/Kconfig` and
  `overlay/drivers/Makefile`.
- Mode: built-in (`CONFIG_KSU=y`), as recommended for non-GKI/old kernels.
  `CONFIG_KSU_MANUAL_SU=y` is the Kconfig default.
- Required config: `CONFIG_KPROBES=y`, `CONFIG_EXT4_FS=y`,
  `CONFIG_KALLSYMS_ALL=y`, `CONFIG_SECURITY_SELINUX=y` (plus
  `CONFIG_SECURITY_NETWORK=y`), and `CONFIG_FTRACE_SYSCALLS=y` (selects
  `CONFIG_TRACING`/`CONFIG_TRACEPOINTS` needed for the `sys_enter`
  tracepoint hook).
- Version is pinned in `overlay/drivers/kernelsu/Kbuild` to
  `KSU_VERSION=35000`, `KSU_VERSION_FULL=v3.0.0-a900f6d8@release`, package
  `com.sukisu.nova`, matching the stock Android 17 SukiSU Nova baseline.
- `overlay/Kbuild` adds `$(obj)/drivers/built-in.a: $(obj)/security/built-in.a`
  so `security/selinux/flask.h` is generated before `drivers/kernelsu`
  compiles its SELinux integration.
- Stock daily driver continues to use SukiSU Nova in bundled `init_boot`
  mode. Standard KernelSU v3.3.2 LKM work is dropped (it fails to boot the
  phone and is not present in the 7.4 final tree).

## Where the kernel comes from

Two lines share the kernel tree layout:

| Line | Script | Purpose |
|---|---|---|
| **7.4 final + PDS + SukiSU Nova** | `scripts/build.sh` | deliverable: `7.4.0-halcyon_rain-aarch64-rN` |
| linux-next | `scripts/build-next.sh` | hardware bring-up reference (official Molokai series) |

The upstream work this project follows is documented in
`docs/UPSTREAM_SERIES.md` (Venkat Yadlapati's `Molokai (SM8845)` +
`Motorola Signature (vantage)` series, v5, in review).

## Verified on hardware (last on-device run: 2026-12-15, 7.4-rc7)

- `fastboot boot` accepts and boots the mainline Image.
- The kernel reaches the initramfs `vantage#` shell over USB ACM.
- The `simpledrm` framebuffer console is visible on the phone screen.
- All six UFS LUNs probe and all GPT partitions are visible in
  `/proc/partitions`; the userdata-sized `sde37` is present but not
  mounted or written.
- `pinctrl-molokai` binds and registers the GPIO chip. The GPIO IRQ
  domain is disabled for bring-up, so keys/touch still defer.
- The SMMU is blacklisted; see the current-state section above.

## Reproducible clean build (2026-12-23, Linux 7.4 final)

Starting from the pristine `linux-7.4.tar.xz` extract, the bring-up config
and the repository alone:

```sh
BRINGUP=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r1
```

produces:

```
Image:            arch/arm64/boot/Image
DTB:              arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
kernelrelease:    7.4.0-halcyon_rain-aarch64-r1
SukiSU Nova:      35000 [v3.0.0-a900f6d8@release], package com.sukisu.nova
```

`scripts/verify.sh` reports **175 enabled device-tree nodes with a
compatible driver, 0 without a built-in driver** and checks PRJC/PDS,
SukiSU Nova, SELinux, tracepoints and handoff options.

## Built and compiled

Kernel side:

- Linux 7.4 final + CachyOS PRJC/PDS (`CONFIG_SCHED_PDS=y`; merged scheduler
  files in `patches/prjc-merged-sched/`, which apply unchanged to final).
- SukiSU Nova v3.0.0 built-in driver (`drivers/kernelsu`, version 35000).
- ALOR/Molokai TLMM (`pinctrl-molokai`), GCC/GPUCC/DISPCC/TCSRCC
  (Kaanapali drivers + Molokai deltas), RPMh RSC/clock/regulators,
  SPMI arbiter, UFS + QMP PHY + ICE + OPP, SCMI CPUfreq over CPUCP
  mailbox, interconnect (ALOR node table + Molokai provider), PMIC
  children (PON/RTC/GPIO/temp alarm), SCM, PDC.
- Adreno 829: catalog entry (chip id `0x44030a00`), `a829_nonctxt_regs`,
  `kaanapali_protect`, GMU RSC bitmask, GPU + GMU device tree nodes and the
  14-point GPU OPP table.
- Display: BOE ILI97680A panel driver (`drm/panel`, DSC 1.2, 5 modes),
  Kaanapali DSI1 controller/PHY, simple-framebuffer passthrough.
- Touch: Goodix Berlin GT9916 on SPI4 (`goodix_berlin_spi`), reset on
  TLMM 161, IRQ on TLMM 55, supplies L4B/L14B added to the PM8550
  regulator container. `&spi4` is enabled in the final board DTS (the
  `.r7` tree had it temporarily disabled for a no-touch experiment).
- `ARM64_FDT_HANDOFF`: the Image embeds the board DTB (`.rodata.dtb`,
  `__handoff_dtb_start/end`) and boots it over the vendor tree when the
  compatible matches, keeping the bootloader memory map/reservations/initrd
  (upstream `chosen/fdt-handoff` binding).
- SMMU: pinned SMR/S2CR and `qcom,handoff-smrs` context-bank handoff in
  `arm-smmu.c`, with noisy diagnostics stripped; still blacklisted at boot.
- Charging/USB-C: `pmic-glink` + `typec` built in, device tree connector
  and `qcom,kaanapali-pmic-glink` node present (needs SoCCP firmware).
- Device tree: `kaanapali-motorola-vantage.dts` on top of `kaanapali.dtsi`,
  with Molokai overrides for TLMM, interconnects, GPU, GPUCC, panel.

User space / tools:

- initramfs with a small static init (shell, markers, `hr.panic`,
  `hr.usb` USB ACM gadget).
- boot/vendor_boot/init_boot v4 packers, super + EROFS extractors,
  firmware fetcher, DTB-vs-driver checker.
- `scripts/build.sh` and `scripts/upgrade-base.sh` handle 7.4 final,
  PRJC/PDS merged files, overlay and SukiSU Nova built-in automatically.

## Test images in `out/`

| Image | Use |
|---|---|
| `boot-stockdtb-rsc.img` | stock DTB, rpmh channel fix, `hr.panic=1` |
| `boot-handoff-rsc.img` | same kernel, boots the built-in DTB |
| `boot-handoff-usb.img` | built-in DTB + `hr.usb=1` (ACM console) |
| `init_boot_port.img` | our initramfs as `init_boot` payload |
| `vendor_boot.img` | our DTB as vendor_boot (not needed with handoff) |

Read `docs/BOOT_TEST.md` before using them; `fw_vantage/init_boot_ksu.img`
and `fw_vantage/init_boot_working_20261223.img` are the rollback baselines.

## Known blockers

1. **7.4 final on-device boot validation** - the 7.4 final + PRJC/PDS +
   SukiSU Nova image builds and passes offline verification, but the last
   hardware boot was 7.4-rc7. Test with `fastboot boot` only after confirming
   the rollback/recovery path.
2. **SMMU / QSMMU v500 handoff** - pinned/handoff code is compiled in but
   `initcall_blacklist=arm_smmu_init` is still required. Without it S2CR
   index 11 aborts; the vendor `moto-kernel` QSMMU v500/TBU implementation
   still needs porting/validation.
3. **GPIO IRQ domain** - the committed no-IRQ workaround registers the GPIO
   chip only. The minimal-IRQ test rebooted after ~16.5 s (cause unknown);
   `gpio-keys` and Goodix touch need the IRQ path finalized.
4. **Touch** - SPI4 pin states are now molokai-correct (gpio48-51,
   `qup1_se4`); controller still needs the GPIO IRQ domain and reset/IRQ
   polarity check.
5. **UFS MCQ** - the DT has no MCQ resources, so the driver falls back to
   legacy mode. UFS and all partitions work; MCQ can be added later.
6. **Display/GPU** - simple-framebuffer works; DRM/DPU/GPU need the SMMU
   handoff and firmware.
7. **Audio, Wi-Fi/BT, charging UI** - not started; many components need
   the LPASS/ADSP/SPSS remoteprocs and pmic-glink.

## Next actions

1. Back up the current stock/SukiSU state and confirm offline recovery,
   then `fastboot boot` the 7.4 final bring-up image and check the initramfs
   shell, UFS, SMMU-bypassed boot and SukiSU Nova built-in init messages.
2. Port/validate the QSMMU v500/TBU handoff from `moto-kernel` and retest
   without `initcall_blacklist=arm_smmu_init`.
3. Resolve the GPIO IRQ domain (no-IRQ vs minimal-IRQ reboot cause); test
   `gpio-keys` and Goodix.
4. Use the init shell to inspect UFS/GPT read-only; do not mount userdata.
5. Then GPU firmware + DRM/panel bring-up and SukiSU Nova manager
   end-to-end check on mainline.

## Moving to a newer base

The repository applies cleanly on the 7.4 tree; the helper handles clone or
local archive extraction, PRJC/PDS merged scheduler files, overlay and
verification:

```sh
./scripts/upgrade-base.sh v7.4 r1
# or: ./scripts/upgrade-base.sh /path/to/linux-7.4.tar.xz r1
```

`patches/prjc-merged-sched/` was merged against 7.4-rc7. 7.4 final only
changed `kernel/sched/core.c` among scheduler files (not in the merged set),
so those files are reused unchanged for final.
