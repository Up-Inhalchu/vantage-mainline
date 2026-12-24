# vantage-mainline

Mainline Linux bring-up for the Motorola Signature `XT2603-1`
(`vantage`, Qualcomm **SM8845 / Molokai**, a Kaanapali derivative; the
vendor software platform string is `canoe`).

Goal: Linux **7.4 final** + CachyOS **PRJC/PDS** scheduler, booting on this
phone. Mainline currently runs **without KSU**; SukiSU Nova mainline
integration is deferred until the bring-up is further along.

> **STATUS: Linux 7.4 final boots on hardware to an initramfs shell and
> DRM/DSI/fbcon display is working.**
> 7.4 final + PRJC/PDS reaches `vantage#` over USB ACM (`/dev/ttyACM0`)
> with all six UFS LUNs visible. A clean build with default fbdev/fbcon
> brings up msm DRM on DSI1 (`card1-DSI-1` enabled, `fb0` = `msmdrmfb`,
> `fbcon` registered, `msm_mdss`/`dsi_isr` interrupts active) and completes
> the Adreno 829 GPU firmware/hardware init. It boots via a
> **zero-partition-write** test flow: `/hr_init` is embedded in the kernel
> built-in initramfs and selected with `rdinit=/hr_init`; the stock
> `init_boot_a` (Android 17 + SukiSU Nova) is never modified and is used
> unchanged when the phone returns to Android. Both SMMUs (`15000000`
> apps-smmu and `3da0000` GPU SMMU) are enabled and hardware-verified
> (11 IOMMU groups, display handoff SMR preserved and its pinned CB2 reused
> by the DRM domain). The minimal GPIO IRQ domain also works: `gpio-keys`
> and Goodix GT9916 touch probe with real IRQs. Read `docs/STATUS.md` first.

## Progress

On hardware:

- [x] Bootloader accepts and boots the 7.4 final image (`fastboot boot`, no writes)
- [x] Kernel reaches the initramfs shell on hardware (`vantage#`)
- [x] Zero-partition-write boot flow with stock `init_boot_a` untouched
- [x] USB ACM console (`hr.usb=1`, `/dev/ttyACM0`) and framebuffer console (`console=tty0`)
- [x] UFS enumerates all six LUNs; Android partitions are visible (nothing mounted/written)
- [x] Molokai TLMM pinctrl binds and registers the GPIO chip + IRQ domain (PDC fallback)
- [x] SMMU enabled on hardware (apps + GPU SMMU, 11 IOMMU groups; handoff pinned CB2 reused by DRM domain)
- [x] GPIO IRQ domain + PDC wakeup parent with simple-domain fallback
- [x] `gpio-keys` and Goodix GT9916 touch probe with working IRQs
- [x] DRM/DPU/DSI1/panel/fbdev/fbcon + Adreno 829 GPU firmware init (hardware-verified)
- [ ] Touch input end-to-end under DRM/Android
- [ ] Audio, camera, video, Wi-Fi/BT, charging UI
- [ ] SukiSU Nova mainline root (deferred; stock Android 17 daily driver uses SukiSU Nova)

In the tree (clean-room built and hardware-tested for boot):

- [x] Linux 7.4 final arm64 with CachyOS PRJC/PDS (`7.4.0-halcyon_rain-aarch64-r1`)
- [x] Official Molokai/vantage upstream series backported
- [x] TLMM, GCC, GPUCC, DISPCC, TCSRCC (Kaanapali drivers + Molokai deltas)
- [x] RPMh RSC/clock/regulators, SPMI arbiter, PMIC children
- [x] UFS + QMP PHY + ICE + OPP, GENI UART/SPI, USB (dwc3/QMP/eUSB2)
- [x] Interconnect (ALOR node table + Molokai provider)
- [x] SCMI CPUfreq over the CPUCP mailbox, SCM, PDC (Molokai ranges)
- [x] Adreno 829 catalog + GPU/GMU device tree + 14-point OPP table
- [x] BOE ILI97680A panel driver (`drm/panel`, DSC 1.2, 5 modes) + DSI1
- [x] Goodix GT9916 touchscreen (SPI4, supplies, reset/IRQ)
- [x] `ARM64_FDT_HANDOFF`: Image embeds the board DTB (upstream binding)
- [x] SMMU pinned/handoff support in `overlay/` (enabled at boot, pinned CB2 reused by display domain)
- [x] Minimal GPIO IRQ domain + Goodix touch / gpio-keys IRQs (hardware-verified)
- [x] Zero-write embedded diagnostic init (`ZEROWRITE=1`, `/hr_init` + `rdinit=/hr_init`)
- [x] Display/GPU bring-up fixes backported and built: DSI PHY digital-top power, GMxC->MX fallback, DSI1 supplies, embedded `gen80900_*` firmware
- [x] initramfs with shell, panic marker and USB ACM console

## Kernel identity

```
package:   linux-halcyon_rain-aarch64-7.4.0-r1
uname -r:  7.4.0-halcyon_rain-aarch64-r1
```

The ARM64 successor of the retired `amd64v3` stack. `rN` is the revision
(`CONFIG_LOCALVERSION`); bump it per build or pass it:
`./scripts/build.sh /path/to/linux-7.4 r2`.

## Device facts (measured)

- SoC: SM8845 v1.0, mainline `qcom,molokai` (Kaanapali derivative)
- CPU: 8x Qualcomm Oryon, 3.32 / 3.80 GHz clusters
- RAM: 16 GB LPDDR5
- Storage: Micron 512 GB UFS (`ufshc@1d84000`)
- GPU: Adreno 829, 1.15 GHz max
- Panel: BOE ILI97680A, 1264x2780, 165 Hz max, DSC
- Touch: Goodix GT9916 (SPI)
- PMIC: PMK8550, PM8550, PM8550VE, PM8010, PMR735D, PMIH010x
- Stock: Android 17, `A171SWVH.21-16-16-2`, kernel 6.12.58-android16-6, rooted with SukiSU Nova v3.0.0

## Two build lines

| Line | Script | Purpose |
|---|---|---|
| **7.4 final + PDS (no KSU)** | `scripts/build.sh` | the deliverable bring-up kernel |
| linux-next | `scripts/build-next.sh` | reference for the official upstream path |

## Build

The build host (Gentoo amd64v3) only needs ordinary packages; nothing in
this repository is packaged for Portage.

```sh
emerge -1 \
	llvm-core/clang llvm-core/lld llvm-core/llvm dev-lang/zig \
	sys-devel/bc sys-devel/bison sys-devel/flex \
	app-arch/cpio app-arch/lz4 app-arch/zstd app-arch/gzip \
	net-misc/rsync dev-build/make dev-util/pahole \
	sys-libs/ncurses sys-libs/zlib dev-libs/openssl dev-lang/python
```

Any atom missing from the main tree lives in `guru`, `gentoo-zh` or the
CachyOS overlay already configured in `repos.conf`; `emerge -s <name>`
finds it. Then clone this repository:

```sh
git clone https://github.com/Up-Inhalchu/vantage-mainline
```

## Building the kernel

```bash
# get the 7.4 final source, e.g. from kernel.org or a local mirror
tar -xJf linux-7.4.tar.xz

# normal deliverable config (vantage_defconfig): Image + DTBs
./scripts/build.sh /path/to/linux-7.4 r1

# bring-up self-recovery config + zero-write hardware test boot image
BRINGUP=1 ZEROWRITE=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r1
# -> out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img
```

`scripts/build.sh` applies the CachyOS PRJC/PDS patch, installs the merged
scheduler files from `patches/prjc-merged-sched/`, overlays `overlay/`
(backported drivers, board DTS, persistent built-in DTB handoff, SMMU
pinned/handoff support, pinctrl bring-up workaround), applies the Kaanapali
DSI1 and panic patches, installs the defconfig and builds `Image` + `dtbs`.

### Zero-partition-write test boot (`ZEROWRITE=1`)

With `ZEROWRITE=1`, `scripts/build.sh` compiles `initramfs/init.c` as a
static `/hr_init`, embeds it (with `/init.sh`) in the kernel's **built-in
initramfs**, and appends `rdinit=/hr_init` to the compiled-in command
line. The resulting boot image is packed into `out/zero-write/`.

On the phone:

```sh
fastboot boot out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img
```

- Only the kernel is booted; **no partition is flashed or erased**.
- The bootloader still supplies the active `init_boot_a` ramdisk, but the
  kernel executes the built-in `/hr_init` instead of Android's `/init`;
  `/init.real` / stock init are not run.
- `/hr_init` mounts only pseudo filesystems (proc/sys/dev/tmpfs/pstore/
  configfs), never mounts UFS/userdata, and exposes a shell on `/dev/ttyGS0`
  (host `/dev/ttyACM0`).
- If the phone's Android USB gadget/ADB module is not enumerating, reboot
  to bootloader over Wi-Fi first:
  `adb -s 192.168.10.234:5555 reboot bootloader`.
- The stock Android 17 + SukiSU Nova baseline in `init_boot_a` stays the
  rollback path; after a test, reset/power-cycle returns to Android.

This is the method used to verify Linux 7.4 final on hardware. The normal
(built-in initramfs empty) Image is still what `scripts/verify.sh` checks.

### SukiSU Nova status

The stock Android 17 daily driver uses **SukiSU Nova v3.0.0** in bundled
`init_boot` mode (`fw_vantage/init_boot_working_20261223.img`). A SukiSU
Nova v3.0.0 built-in integration (`CONFIG_KSU=y`) was tested on 7.4 final
and caused an early boot failure before init; the same kernel without KSU
boots normally. The mainline tree therefore contains **no KSU** for now.
Standard KernelSU v3.3.2 LKM is obsolete and not carried.

## Verify

```bash
./scripts/verify.sh /path/to/built/linux-tree
```

Checks the Image, the release name, the board DTB, DTB-vs-driver coverage
and the key board options (`ARM64_FDT_HANDOFF`, Molokai TLMM/ICC, GPUCC,
DRM + panel, pstore, PRJC/PDS).

The repository is self-contained: starting from the untouched
`linux-7.4.tar.xz`, a clean build succeeds and `scripts/verify.sh` reports
**174 enabled DT nodes, 0 without a driver**.

### Moving to a newer base

Whole trees are large; the helper handles extraction/clone, PRJC/PDS,
overlay, build and verify:

```sh
./scripts/upgrade-base.sh v7.4 r1
# or from an already downloaded kernel.org tarball
./scripts/upgrade-base.sh /path/to/linux-7.4.tar.xz r1
```

The merged PRJC/PDS scheduler files in `patches/prjc-merged-sched/` were
generated against 7.4-rc7. 7.4 final changed only `kernel/sched/core.c`
among the scheduler files (one upstream fix, not part of the merged set),
so the same merged files apply unchanged to 7.4 final.

## Test on the phone

Nothing is flashed by default. The preferred flow is:

```sh
adb reboot bootloader        # Wi-Fi adb is fine on this phone
fastboot boot out/zero-write/boot-zerowrite-7.4.0-halcyon_rain-aarch64-r1.img
```

Then connect to `/dev/ttyACM0` for the `vantage#` shell and read
`dmesg` / `/proc/partitions`; send `reboot` in the shell to return to
Android. `docs/BOOT_TEST.md` covers the images, the older `init_boot`
workflow and rollback; `fw_vantage/init_boot_ksu.img` and
`fw_vantage/init_boot_working_20261223.img` are the rooted rollback
baselines.

## Tools

| Tool | Use |
|---|---|
| `scripts/bootimg.py` | boot / vendor_boot / init_boot v4 pack and unpack |
| `scripts/mkinitramfs.sh` | static initramfs (shell, `hr.panic`, `hr.usb`) |
| `scripts/mkimage.sh` | pack Image + DTB into boot/vendor_boot |
| `scripts/next-test.sh` | one test round incl. pstore report |
| `scripts/adb-net.sh` | reconnect adb over Wi-Fi after a reboot |
| `scripts/pstore_report.sh` | summarise a mainline boot log |
| `scripts/verify.sh` | built-tree sanity checks |
| `scripts/selftest.sh` | regression checks for the tools themselves |
| `scripts/upgrade-base.sh` | move the port to a newer `-rc`/final base |
| `scripts/base-diff.sh` | warn when overlay files changed upstream |
| `scripts/super_extract.py` | read `super.img_sparsechunk.*` in place |
| `scripts/erofs_extract.py` | minimal EROFS reader (vendor partition) |
| `scripts/fetch_firmware.sh` | pull GPU firmware out of the stock zip |
| `scripts/panel_commands.py` | vendor DSI command blobs to mainline C |
| `scripts/check_dtb_drivers.py` | DT nodes vs built-in drivers |

## Layout

```text
patches/          CachyOS PRJC 7.4 patch + merged scheduler, DSI1, panic/pstore
overlay/          files copied into the kernel tree (DTS, drivers, SMMU, pinctrl)
configs/          vantage_defconfig, vantage_bringup_defconfig
dts/              stock DTBs, upstream DTS reference, panel data
initramfs/        init.c + init.sh for the bring-up/zero-write initramfs
vendor-drivers/   Motorola vendor driver sources (reference/fallback)
scripts/          build, test and extraction tools
docs/STATUS.md    consolidated state and next actions
docs/BOOT_LOG.md  what the hardware boots showed
docs/BOOT_TEST.md how to test without losing data
docs/UPSTREAM_SERIES.md  the official Molokai/vantage series
docs/UPSTREAM.md  upstream coverage survey
docs/GPU.md       GPU stack (msm + Freedreno + Turnip)
```

## Safety

- Kernel images never touch `userdata` / `metadata`.
- Tests use `fastboot boot` (no write) by default; the zero-write
  `ZEROWRITE=1` image never writes `init_boot` either.
- `fw_vantage/init_boot_ksu.img` / `fw_vantage/init_boot_working_20261223.img`
  restore the rooted stock `init_boot` states.
- Before writing `init_boot` again, keep a verified offline/UFS-programmer
  recovery path: the 2026-12-15 incident corrupted other partitions, not
  `init_boot`; data was preserved by aligning the partition table offline.
- The phone runs stock Android 17 (`A171SWVH.21-16-16-2`) + **SukiSU Nova
  v3.0.0**; userdata is intact. Root policy is SukiSU Nova only (the standard
  KernelSU v3.3.2 LKM path is dropped because it fails to boot the phone).
