# Project status

Last updated: 2026-12-23 (stock Android 17 + SukiSU Nova; mainline 7.4 final upgrade in progress).

## Current hardware state (2026-12-23)

- Daily driver: stock Android 17 (`A171SWVH.21-16-16-2`) + SukiSU Nova
  v3.0.0, data intact. The current `init_boot` is backed up as
  `fw_vantage/init_boot_working_20261223.img`.
- Mainline target moved from 7.4-rc7 to Linux **v7.4 final**; 7.4-rc7 +
  PRJC/PDS had reached the initramfs `vantage#` shell.
- USB ACM console works on the host as `/dev/ttyACM0` (`1d6b:0104`);
  the initramfs configures the gadget in peripheral mode.
- The simple-framebuffer console is active on the phone screen
  (`console=tty0`, `fbcon=map:0`).
- UFS attaches all six LUNs (`sda`–`sdf`); the 466,155,500-block
  `sde37` partition is the userdata-sized partition. Nothing is mounted
  or written by the bring-up initramfs.
- `pinctrl-molokai` now binds and registers the GPIO chip. The GPIO
  IRQ domain is deliberately disabled for bring-up, so `gpio-keys` and
  the Goodix touch controller still wait for their IRQ.
- The SMMU is still bypassed with `initcall_blacklist=arm_smmu_init`.
  Without that workaround, programming S2CR index 11 aborts; the vendor
  `moto-kernel` tree contains the QSMMU v500/TBU implementation that
  needs to be ported.
- Root policy is **SukiSU Nova v3.0.0** (`com.sukisu.nova`, bundled
  mode). Mainline 7.4 integration is pending. The standard KernelSU
  v3.3.2 LKM path is dropped because it fails to boot the phone.
- The 2026-12-15 black-screen incident was traced to other corrupted
  partitions, not `init_boot`; the phone was recovered by offline
  partition-table-aligned flashing and userdata stayed intact. Keep the
  offline UFS/partition-table recovery path ready before any further
  `init_boot` writes.

## Where the kernel comes from

Two lines share one tree layout:

| Line | Script | Purpose |
|---|---|---|
| **7.4 + PDS** | `scripts/build.sh` | the deliverable: `7.4.0-rc7-halcyon_rain-aarch64-rN`, CachyOS PRJC/PDS |
| linux-next | `scripts/build-next.sh` | hardware bring-up reference (official Molokai series) |

The upstream work this project follows is documented in
`docs/UPSTREAM_SERIES.md` (Venkat Yadlapati's `Molokai (SM8845)` +
`Motorola Signature (vantage)` series, v5, in review).

## Verified on hardware (2026-12-15)

- `fastboot boot` accepts and boots the 7.4-rc7 image.
- The kernel reaches the initramfs `vantage#` shell over USB ACM.
- The `simpledrm` framebuffer console is visible on the phone screen.
- All six UFS LUNs probe and all GPT partitions are visible in
  `/proc/partitions`; the userdata-sized `sde37` is present but not
  mounted or written.
- `pinctrl-molokai` binds and registers the GPIO chip. The GPIO IRQ
  domain is disabled for bring-up, so keys/touch still defer.
- The SMMU is blacklisted; see the current-state section above.

## Reproducible clean build (verified 2026-12-14)

Starting from the untouched `cachyos-7.4-rc6-2.tar.gz` extract and only the
repository (`scripts/build.sh`), a full build succeeds:

```
Image:            arch/arm64/boot/Image
DTB:              arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
kernelrelease:    7.4.0-rc6-halcyon_rain-aarch64-r0
```

`scripts/verify.sh` on that tree reports **176 enabled device-tree nodes with
a compatible, 0 without a built-in driver**.

## Built and compiled

Kernel side:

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
  regulator container.
- `ARM64_FDT_HANDOFF`: the Image embeds the board DTB (name selected with
  `CONFIG_ARM64_FDT_HANDOFF_DTB`) and boots it over the vendor tree,
  keeping the bootloader memory map/reservations/initrd (upstream
  `chosen/fdt-handoff` binding).
- Charging/USB-C: `pmic-glink` + `typec` built in, device tree connector
  and `qcom,kaanapali-pmic-glink` node present (needs SoCCP firmware).
- Device tree: `kaanapali-motorola-vantage.dts` on top of `kaanapali.dtsi`,
  with Molokai overrides for TLMM, interconnects, GPU, GPUCC, panel.

User space / tools:

- initramfs with a small static init (shell, markers, `hr.panic`,
  `hr.usb` USB ACM gadget).
- boot/vendor_boot/init_boot v4 packers, super + EROFS extractors,
  firmware fetcher, DTB-vs-driver checker.

## Test images in `out/`

| Image | Use |
|---|---|
| `boot-stockdtb-rsc.img` | stock DTB, rpmh channel fix, `hr.panic=1` |
| `boot-handoff-rsc.img` | same kernel, boots the built-in DTB |
| `boot-handoff-usb.img` | built-in DTB + `hr.usb=1` (ACM console) |
| `init_boot_port.img` | our initramfs as `init_boot` payload |
| `vendor_boot.img` | our DTB as vendor_boot (not needed with handoff) |

Read `docs/BOOT_TEST.md` before using them; `init_boot_ksu.img` in
`fw_vantage/` is the rollback image.

## Known blockers

1. **SMMU / QSMMU v500 handoff** - the mainline `qcom,smmu-500` path
   aborts on the S2CR write at index 11. The vendor `moto-kernel` tree has
   the QSMMU v500/TBU implementation (halt/resume, stream-id ranges,
   `qcom,handoff-smrs`) that still needs to be ported. Current bring-up
   keeps `initcall_blacklist=arm_smmu_init`.
2. **GPIO IRQ domain** - the GPIO chip is registered, but the IRQ domain
   is skipped until the PDC wakeup-parent path is validated. `gpio-keys`
   and the Goodix touch controller therefore fail with `-ENXIO`/`-EPROBE_DEFER`.
3. **Touch** - SPI4 pin states are now molokai-correct (gpio48-51,
   `qup1_se4`); the controller still needs the GPIO IRQ domain and the
   reset/IRQ polarity check.
4. **SukiSU Nova on mainline 7.4** - the stock Android 17 daily baseline
   uses SukiSU Nova v3.0.0 (bundled init_boot + kernelsu.ko); build and
   integrate the matching SukiSU Nova module/ksuinit for mainline 7.4.
   Standard KernelSU v3.3.2 LKM is dropped (it fails to boot the phone).
5. **UFS MCQ** - the DT has no MCQ resources, so the driver falls back to
   legacy mode. UFS and all partitions work; MCQ can be added later.
6. **Display/GPU** - simple-framebuffer works; DRM/DPU/GPU need the SMMU
   handoff and firmware.
7. **Audio, Wi-Fi/BT, charging UI** - not started; many components need
   the LPASS/ADSP/SPSS remoteprocs and pmic-glink.

## Next actions

1. Port the QSMMU v500/TBU handoff from `moto-kernel` and retest without
   `initcall_blacklist=arm_smmu_init`.
2. Restore the GPIO IRQ domain now that the SPI4 pin states are correct;
   test `gpio-keys` and Goodix.
3. Build and integrate SukiSU Nova v3.0.0 for mainline 7.4 (bundled
   init_boot + kernelsu.ko) and verify with the SukiSU Nova manager.
4. Use the init shell to inspect UFS/GPT read-only; do not mount userdata.
5. Then GPU firmware + DRM/panel bring-up.

## Moving to a newer -rc (e.g. 7.4-rc7)

The repository applies on top of any 7.4 tree; only whole files are
overlaid, so a rebase is mechanical:

```sh
# preferred source: GitHub archive (fast, resumable by the browser/curl)
#   https://github.com/torvalds/linux/archive/refs/tags/v7.4-rc7.zip
./scripts/upgrade-base.sh /path/to/v7.4-rc7.zip r1
# or let it clone
./scripts/upgrade-base.sh v7.4-rc7 r1
```

which clones the tag, applies PRJC plus the manual fixes
(`patches/0003-prjc-manual-fix.patch`), overlays this repository without the
rc6 scheduler snapshots, builds and runs `scripts/verify.sh`.

and bump `CONFIG_LOCALVERSION` (the `rN` suffix) so the release name shows
the new base (`7.4.0-rc7-halcyon_rain-aarch64-rN`).

### Cheap route: tag-to-tag delta (used for rc6 -> rc7)

A full tree is ~230 MB over a slow link; the delta is under 1 MB:

```sh
curl -o rc6-to-rc7.diff \
  'https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/rawdiff/?id=v7.4-rc6&id2=v7.4-rc7'
tar xzf cachyos-7.4-rc6-2.tar.gz           # any copy of the old base
cd cachyos-7.4-rc6-2
patch -p1 -R < ../rc6-to-rc7.diff          # cgit emits this diff reversed
SKIP_SCHED_OVERLAY=1 ../../vantage-port/scripts/build.sh "$PWD" r1
```

`patch -R` with cgit's `rawdiff` produced EXTRAVERSION `-rc7` with 0 rejects.

Status of that move: `v7.4-rc7` was requested on 2026-12-14, but the
kernel.org and GitHub endpoints keep dropping the transfer (git clone ends
with "early EOF" after ~130 MB). A background retry loop is running; the
tooling above is ready so the upgrade is one command once the source is on
disk. Until then rc6 stays the tested base.

The upstream default scheduler is EEVDF (`kernel/sched/fair.c`); PRJC/PDS
replaces the class. The PRJC patch does **not** rebase cleanly onto rc7:
140 hunks in 36 files (all scheduler integration points) reject there,
while rc6 only has 2. Those files are three-way merged per file (base = rc6 vanilla, ours = rc7
vanilla, theirs = rc6+PRJC); `git merge-file` reports **0 conflicts** for all
36 files on this cycle. The merged scheduler files are stored in
`patches/prjc-rc7-sched/` so the rc7+PDS build is reproducible without
re-running the merge.

Rebuilding rc7 with PRJC needs the patch rebased (or a dedicated porting
pass); shipping a half-applied scheduler is not acceptable.

Deliberately still on **rc6** for the pending hardware boot test: the image
under test and the release name are already verified on the phone, and
switching base invalidates that comparison for no functional gain. Move to
rc7 once the ICC/RPMh boot issue is closed on hardware.
