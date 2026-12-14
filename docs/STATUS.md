# Project status

Last updated: 2026-12-14 (offline work; hardware temporarily unavailable).

## Where the kernel comes from

Two lines share one tree layout:

| Line | Script | Purpose |
|---|---|---|
| **7.4 + PDS** | `scripts/build.sh` | the deliverable: `7.4.0-rc6-halcyon_rain-aarch64-rN`, CachyOS PRJC/PDS |
| linux-next | `scripts/build-next.sh` | hardware bring-up reference (official Molokai series) |

The upstream work this project follows is documented in
`docs/UPSTREAM_SERIES.md` (Venkat Yadlapati's `Molokai (SM8845)` +
`Motorola Signature (vantage)` series, v5, in review).

## Verified on hardware

- `fastboot boot` accepts and boots our kernel image (bootloader OK).
- With the **stock vendor DTB**, the kernel reaches driver probing and
  prints:

```
qnoc-alor ... failed to register ICC provider: -517
rpmh ...rsc: probe with driver rpmh failed with error -22
```

  Everything after that defers or stalls; no shell is reached.
- The `-22` is now fixed in the tree (the vendor tree keeps
  `qcom,tcs-config` in `drv@N/channel@0`); not yet re-tested on hardware.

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

## Built and compiled (not yet booted)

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

1. **RPMh/ICC stall with the stock DTB** - fix landed, needs one boot to
   confirm (`-22` must disappear from the log).
2. **No interactive console yet** - needs `init_boot` written with our
   ramdisk (`hr.usb=1`) or a UART.
3. **Display pipeline** - panel driver exists; DPU/DSI glue untested.
4. **GPU firmware** - `gen80900_*` must be extracted from the stock vendor
   partition with `scripts/fetch_firmware.sh` and installed.
5. **Touch** - device tree and driver are in place but untested; the
   vendor IRQ flags differ (falling edge) and reset polarity must be
   confirmed on hardware.
6. **Video / camera** - `kaanapali.dtsi` in 7.4 has the video/camera clock
   controllers but no `iris`/`camss` nodes yet, so these subsystems cannot
   be described until the upstream SoC dtsi grows them.
7. **Audio, Wi-Fi/BT, charging UI** - not started; many
   components need the LPASS/ADSP/SPSS remoteprocs and pmic-glink, which
   are built-in now but untested.

## Next actions

1. Hardware free: boot `boot-stockdtb-rsc.img`, read
   `/sys/fs/pstore/console-ramoops-0`; confirm the log gets past the ICC
   providers.
2. Then `boot-handoff-rsc.img`: same expectation with the built-in tree.
3. Then write `init_boot_port.img` and boot `boot-handoff-usb.img` to get
   a `ttyGS0` console.
4. Then GPU firmware + panel bring-up.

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
