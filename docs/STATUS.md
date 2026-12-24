# Project status

Last updated: 2026-12-24 (Linux 7.4 final + PRJC/PDS, no KSU; zero-write
hardware boot + DRM/DSI/fbdev/fbcon + Adreno 829 verified; SukiSU Nova
mainline deferred).

## Current state

- Daily phone: stock Android 17 (`A171SWVH.21-16-16-2`) + **SukiSU Nova
  v3.0.0** (`com.sukisu.nova`, bundled `init_boot` + `kernelsu.ko`), userdata
  intact. Working `init_boot` backup:
  `fw_vantage/init_boot_working_20261223.img` (`sha256 a26e948e…`).
- Mainline target: **Linux v7.4 final** (`tag v7.4`, commit
  `87b69755cfd30f028f8f8822a7f1ea88036f7d88`, official tarball
  `linux-7.4.tar.xz`) + CachyOS PRJC/PDS.
- **Hardware boot + display verified (2026-12-24)**: 7.4 final + PRJC/PDS,
  built without KSU, reaches the initramfs `vantage#` shell over USB ACM
  (`/dev/ttyACM0`) with all six UFS LUNs visible. A clean-room build with
  default fbdev/fbcon brings up msm DRM on DSI1: `card1-DSI-1` is
  `enabled`, `fb0` is `msmdrmfb`, `fbcon` is registered, DSI command
  transfers complete (`SETCRTC done`) and `msm_mdss`/`dsi_isr` interrupts
  are active. The phone was returned to stock Android afterwards.
- Boot test was **zero-partition-write**: `/hr_init` + `/init.sh` are
  embedded in the kernel built-in initramfs, `rdinit=/hr_init` is appended to
  the compiled command line, and only `fastboot boot` is used. Stock
  `init_boot_a` is untouched and supplies the active ramdisk in RAM, but the
  kernel runs `/hr_init` instead of Android's `/init`/SukiSU `ksuinit`.
  `/hr_init` mounts only proc/sys/dev/tmpfs/pstore/configfs, never UFS.
- The normal mainline tree (and clean-room build) contains **no KSU**:
  `CONFIG_KSU` is removed from both defconfigs and `overlay/drivers/kernelsu`
  is gone. A temporary SukiSU Nova v3.0.0 built-in integration was tested and
  caused an early boot failure before init; the same kernel without KSU boots
  correctly. Mainline SukiSU is deferred until after bring-up; stock Android
  daily still runs SukiSU Nova.
- **GPIO IRQ domain + touch are working (2026-12-24)**: `pinctrl-msm` now
  resolves the PDC `wakeup-parent` normally and falls back to the simple
  TLMM GPIO IRQ domain if the parent is unavailable (instead of deferring
  forever). On hardware with SMMU enabled, `gpiochip_add_data` returns 0,
  `gpio-keys` registers (`input3`), and Goodix GT9916 probes on SPI4 as
  `Goodix Berlin Capacitive TouchScreen` (`spi0.0/input/input2`) with
  `/proc/interrupts` showing `msm-gpio 55 Edge goodix-berlin`,
  `msm-gpio 124 Edge AI Key`, and `spmi-gpio 5 Edge Volume Up`. The earlier
  16.5 s reboot did not reproduce. Touch IRQ counts are high during probe
  (~4.4k) but the system stays stable; end-to-end touch input still needs
  DRM/Android userspace validation.
- **Display, DRM, fbdev/fbcon and Adreno 829 verified (2026-12-24)**:
  the board DTS enables `&mdss`, `&mdss_dsi1` and `&mdss_dsi1_phy`
  with the stock DTB supplies `vdda` (`vreg_l2f_1p2`) and `vdds`
  (`vreg_l2i_0p9`). Fixes in `overlay/`:
  - `drm/msm/dsi/phy`: power the PHY digital top (`DIGTOP_PWRDN_B`)
    together with the 7nm PLL bias, so the first PLL prepare from clock
    reparenting can lock. Fixes `DSI PLL(1) lock failed,
    status=0x00000000` and the `dsi1_phy_pll_out_* already
    disabled/unprepared` warnings.
  - `drm/msm/adreno`: treat an empty `gmxc.lvl` command-DB entry as
    absent and fall back to `mx.lvl` for GX votes. Fixes the Adreno 829
    GMU hang on the first `HFI_H2F_MSG_GX_BW_PERF_VOTE`, followed by the
    `GMU OOB set GPU_SET` timeout.
  - `iommu/arm-smmu`: `qcom,handoff-smrs` pins the display stream's S2CR
    to bootloader CB2. Linux previously allocated a different CB for the
    DRM domain, so CB2 stayed disabled without Linux page tables and the
    first DSI command DMA (`REG_DSI_TRIG_DMA`) stalled the system.
    `arm_smmu_alloc_context_bank()` now reuses the pinned handoff CB for
    its matching stream and `arm_smmu_free_sme()` preserves the pinned
    mapping. This fixes the modeset/DSI hang.
  `scripts/build.sh` with `ZEROWRITE=1` also embeds the four
  `gen80900_*` firmware files from `../fw_vantage/firmware` (override with
  `GPU_FW_DIR`; use the OEM-signed `firmware_mnt/image/gen80900_zap.mbn`,
  see `docs/GPU.md`) into the built-in initramfs. A clean-room build passes
  `scripts/verify.sh` (174 enabled DT nodes, 0 without a built-in driver)
  and a zero-write boot with default fbdev/fbcon reaches `/hr_init` with
  `card1-DSI-1=enabled`, `fb0=msmdrmfb`, `fbcon` registered and active
  `msm_mdss`/`dsi_isr` interrupts. A few boot-time `Unhandled context
  fault` messages remain for the bootloader framebuffer IOVAs while the
  default DMA domain owns CB2 before the DRM domain takes over; they are
  handled and do not block boot, but should be cleaned up. Android
  userspace/touch end-to-end validation is still pending. The phone
  remains on stock Android 17 + SukiSU Nova, untouched until testing.
- **SMMU is enabled and hardware-verified (2026-12-24)**: both `15000000`
  apps-smmu and `3da0000` GPU SMMU probe with `qcom,handoff-smrs` SMR idx 2
  (sid 0x800 mask 0x2 cb 2) preserved, 11 IOMMU groups are created, and
  UFS/crypto/USB/QUP attach to translated domains. The pinned CB2 is now
  reused by the display IOMMU domain instead of leaving the pinned S2CR
  pointed at an unused/disabled bank. The previous S2CR index 11
  external abort was caused by `qupv3_4`/`gpi_dma4` being left enabled in
  the upstream Kaanapali DTS with stream IDs 0x523/0x536 that the stock
  board DTS does not use; disabling both fixed it. Vendor QSMMU v500/TBU
  debug/actlr/3-level-table support is still to be ported/validated for
  full GPU/DPU use.
- The 2026-12-15 black-screen incident was traced to other corrupted
  partitions, not `init_boot`; the phone was recovered by offline
  partition-table-aligned flashing and userdata stayed intact. Keep the
  offline UFS/partition-table recovery path ready before any further
  `init_boot` writes or risky flashing; prefer zero-write `fastboot boot`.

## Zero-write hardware test flow

```sh
BRINGUP=1 ZEROWRITE=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r1
# -> out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img

adb -s 192.168.10.234:5555 reboot bootloader   # Wi-Fi adb if Android USB is not enumerating
fastboot boot out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img
```

Observed on 2026-12-24:

- `fastboot boot` accepted the image; USB ACM enumerated as `1d6b:0104`
  about 14 s after boot and `/dev/ttyACM0` appeared.
- Shell `vantage#` responded; `cat /proc/version` showed
  `7.4.0-halcyon_rain-aarch64-r1`; `/proc/cmdline` included
  `rdinit=/hr_init` (SMMU no longer blacklisted).
- `/proc/partitions` showed all six UFS LUNs (`sda`–`sdf`), including the
  466,155,500-block userdata-sized `sde37`; nothing mounted or written.
- dmesg confirmed `Run /hr_init as init process`, `MSM-GPIO: after
  gpiochip_add_data ret=0`, dwc3 deferred-probe timeout followed by the ACM
  gadget, UFS SCSI LUNs, and Goodix still deferred for IRQ.
- Shell `reboot` returned to stock Android 17; data intact.
- SMMU-enabled retest: `smmu.0x0000000015000000` and
  `smmu.0x0000000003da0000` both present in `/sys/class/iommu`, 11 IOMMU
  groups, UFS attached through the SMMU, USB ACM shell reached in ~2 s.

## Where the kernel comes from

| Line | Script | Purpose |
|---|---|---|
| **7.4 final + PDS (no KSU)** | `scripts/build.sh` | deliverable: `7.4.0-halcyon_rain-aarch64-rN` |
| linux-next | `scripts/build-next.sh` | hardware bring-up reference (official Molokai series) |

The upstream work this project follows is documented in
`docs/UPSTREAM_SERIES.md` (Venkat Yadlapati's `Molokai (SM8845)` +
`Motorola Signature (vantage)` series, v5, in review).

## Reproducible clean build (2026-12-24, Linux 7.4 final, no KSU)

Starting from pristine `linux-7.4.tar.xz` and the repository alone:

```sh
BRINGUP=1 ZEROWRITE=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r1
```

produces:

```
Image:            arch/arm64/boot/Image
DTB:              arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
zero-write boot:  out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img
kernelrelease:    7.4.0-halcyon_rain-aarch64-r1
```

`scripts/verify.sh` checks the Image, release, board DTB, built-in driver
coverage and board/PRJC options. The bring-up DTB has 174 enabled DT nodes
with a compatible driver and 0 without a built-in driver.

## Built and compiled

Kernel side:

- Linux 7.4 final + CachyOS PRJC/PDS (`CONFIG_SCHED_PDS=y`; merged scheduler
  files in `patches/prjc-merged-sched/`, which apply unchanged to final).
- ALOR/Molokai TLMM (`pinctrl-molokai`), GCC/GPUCC/DISPCC/TCSRCC
  (Kaanapali drivers + Molokai deltas), RPMh RSC/clock/regulators,
  SPMI arbiter, UFS + QMP PHY + ICE + OPP, SCMI CPUfreq over CPUCP
  mailbox, interconnect (ALOR node table + Molokai provider), PMIC
  children (PON/RTC/GPIO/temp alarm), SCM, PDC.
- Adreno 829: catalog entry (chip id `0x44030a00`), `a829_nonctxt_regs`,
  `kaanapali_protect`, GMU RSC bitmask, GPU + GMU device tree nodes and the
  14-point GPU OPP table.
- Display: BOE ILI97680A panel driver (`drm/panel`, DSC 1.2, 5 modes),
  Kaanapali DSI1 controller/PHY, msm DRM/DPU fbdev+fbcon (hardware-verified),
  simple-framebuffer handoff for early boot.
- Touch/GPIO: Goodix Berlin GT9916 on SPI4 (`goodix_berlin_spi`), reset on
  TLMM 161, IRQ on TLMM 55, supplies L4B/L14B added to the PM8550 regulator
  container. `pinctrl-msm` uses the PDC wakeup parent when present with a
  simple GPIO IRQ-domain fallback; both Goodix and `gpio-keys` probe and
  register IRQs on hardware.
- `ARM64_FDT_HANDOFF`: the Image embeds the board DTB (`.rodata.dtb`,
  `__handoff_dtb_start/end`) and boots it over the vendor tree when the
  compatible matches, keeping the bootloader memory map/reservations/initrd.
- SMMU: pinned SMR/S2CR and `qcom,handoff-smrs` context-bank handoff in
  `arm-smmu.c`, including pinned CB reuse by the display domain; enabled and
  hardware-verified. `qupv3_4`/`gpi_dma4` are disabled because those QUP4
  stream IDs are not present on the stock vantage board.
- Charging/USB-C: `pmic-glink` + `typec` built in, device tree connector
  and `qcom,kaanapali-pmic-glink` node present (needs SoCCP firmware).
- Device tree: `kaanapali-motorola-vantage.dts` on top of `kaanapali.dtsi`,
  with Molokai overrides for TLMM, interconnects, GPU, GPUCC, panel.

User space / tools:

- initramfs with a small static init (shell, markers, `hr.panic`,
  `hr.usb` USB ACM gadget), usable as a normal init_boot ramdisk or as
  built-in `/hr_init` with `ZEROWRITE=1`.
- boot/vendor_boot/init_boot v4 packers, super + EROFS extractors,
  firmware fetcher, DTB-vs-driver checker.
- `scripts/build.sh` and `scripts/upgrade-base.sh` handle 7.4 final,
  PRJC/PDS merged files and overlay automatically.

## Known blockers

1. **QSMMU v500/TBU advanced support** - SMMUs are enabled, basic
   translation works and DRM/DSI/fbcon is up; vendor QSMMU v500/TBU
   halt/actlr/3-level-table/ATOS and full GPU/DPU tuning still need
   porting/validation.
2. **Boot-display handoff noise** - before the DRM domain takes over CB2,
   the default DMA domain owns the pinned bank and a few CB2 context faults
   are logged for the bootloader framebuffer IOVAs. They are handled and
   do not block boot, but should be eliminated or deferred cleanly.
3. **Touch end-to-end** - Goodix GT9916 probes and gets its IRQ; input event
   validation under DRM and Android userspace is still pending.
4. **UFS MCQ** - the DT has no MCQ resources, so the driver falls back to
   legacy mode. UFS and all partitions work; MCQ can be added later.
5. **Android userspace / audio / Wi-Fi/BT / charging UI** - mainline boots to
   the diagnostic initramfs, not Android yet; many components need the
   LPASS/ADSP/SPSS remoteprocs, pmic-glink and userspace validation.
6. **SukiSU Nova on mainline** - deferred. The temporary built-in
   `CONFIG_KSU=y` integration failed before init on hardware; mainline
   defaults to no KSU. Stock Android 17 daily still uses SukiSU Nova bundled
   in `init_boot`.

## Next actions

1. Validate touch input end-to-end under the working DRM/fbcon path and
   Android userspace; clean up the early boot-display handoff fault noise.
2. Continue QSMMU v500/TBU advanced support for full GPU/DPU tuning.
3. Implement UFS MCQ; then bring up audio, Wi-Fi/BT and charging UI
   (LPASS/ADSP/SPSS remoteprocs, pmic-glink).
4. Move from the diagnostic initramfs toward Android userspace boot while
   keeping userdata/metadata read-only until recovery is fully proven.
5. Revisit SukiSU Nova mainline integration after the bring-up stabilizes
   (find the early built-in KSU failure and retest with zero-write image).

## Moving to a newer base

The repository applies cleanly on the 7.4 tree; the helper handles clone or
local archive extraction, PRJC/PDS merged scheduler files, overlay, build
and verification:

```sh
./scripts/upgrade-base.sh v7.4 r1
# or: ./scripts/upgrade-base.sh /path/to/linux-7.4.tar.xz r1
```

`patches/prjc-merged-sched/` was merged against 7.4-rc7. 7.4 final only
changed `kernel/sched/core.c` among scheduler files (not in the merged set),
so those files are reused unchanged for final.
