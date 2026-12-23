# vantage-mainline

Mainline Linux bring-up for the Motorola Signature `XT2603-1`
(`vantage`, Qualcomm **SM8845 / Molokai**, a Kaanapali derivative; the
vendor software platform string is `canoe`).

Goal: Linux **7.4-rc7** + CachyOS **PRJC/PDS** scheduler, booting on this phone.

> **STATUS: boots to an initramfs shell on hardware.**
> 7.4-rc7 + PRJC/PDS reaches userspace via the stock vendor-DTB handoff,
> brings up the USB ACM console (`/dev/ttyACM0`), the simple-framebuffer
> console, and all UFS LUNs/partitions. The SMMU driver is temporarily
> blacklisted; the QSMMU v500 TBU handoff is the remaining blocker for
> GPU/display acceleration. Read `docs/STATUS.md` first.

## Progress

On hardware:

- [x] Bootloader accepts and boots the mainline image (`fastboot boot`)
- [x] Kernel reaches the initramfs shell on hardware
- [x] USB ACM console (`hr.usb=1`) and framebuffer console (`console=tty0`)
- [x] UFS enumerates all six LUNs; Android partitions are visible
- [x] Molokai TLMM pinctrl binds and registers the GPIO chip
- [ ] SMMU handoff (QSMMU v500 / TBU); currently `initcall_blacklist=arm_smmu_init`
- [ ] GPIO IRQ domain (keys/touch wait for it)
- [ ] SukiSU Nova v3.0.0 on mainline 7.4 (stock Android 17 daily baseline uses SukiSU Nova)

In the tree (built and clean-room verified, see below):

- [x] Linux 7.4-rc7 arm64 with CachyOS PRJC/PDS (`7.4.0-rc7-halcyon_rain-aarch64-r0`)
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
- [x] initramfs with shell, panic marker and USB ACM console
- [ ] Audio, camera, video, Wi-Fi/BT, charging UI

## Kernel identity

```
package:   linux-halcyon_rain-aarch64-7.4.0-rc7-r0
uname -r:  7.4.0-rc7-halcyon_rain-aarch64-r0
```

The ARM64 successor of the retired `amd64v3` stack. `rN` is the revision
(`CONFIG_LOCALVERSION`); bump it per build or pass it:
`./scripts/build.sh /path/to/linux-7.4-rc6 r2`.

## Device facts (measured)

- SoC: SM8845 v1.0, mainline `qcom,molokai` (Kaanapali derivative)
- CPU: 8x Qualcomm Oryon, 3.32 / 3.80 GHz clusters
- RAM: 16 GB LPDDR5
- Storage: Micron 512 GB UFS (`ufshc@1d84000`)
- GPU: Adreno 829, 1.15 GHz max
- Panel: BOE ILI97680A, 1264x2780, 165 Hz max, DSC
- Touch: Goodix GT9916 (SPI)
- PMIC: PMK8550, PM8550, PM8550VE, PM8010, PMR735D, PMIH010x
- Stock: Android 17, `A171SWVH.21-16-16-2`, kernel 6.12.58-android16-6

## Two build lines

| Line | Script | Purpose |
|---|---|---|
| **7.4-rc7 + PDS** | `scripts/build.sh` | the deliverable kernel |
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
./scripts/build.sh /path/to/linux-7.4-rc6          # Image + DTBs
./scripts/mkinitramfs.sh                            # out/initramfs.cpio.gz
./scripts/mkimage.sh \
  /path/to/linux-7.4-rc6/arch/arm64/boot/Image \
  /path/to/linux-7.4-rc6/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
```

`scripts/build.sh` applies the PRJC patch, overlays `overlay/` (7.4-rc6
scheduler fixes, backported drivers, DTB selection), installs
`configs/vantage_defconfig` and builds `Image` + `dtbs`.

The repository is self-contained: starting from the untouched
`cachyos-7.4-rc6-2.tar.gz` extract, a clean build succeeds and
`scripts/verify.sh` reports **176 enabled DT nodes, 0 without a driver**.

## Verify

```bash
./scripts/verify.sh /path/to/built/linux-tree
```

Checks the Image, the release name, the board DTB, DTB-vs-driver coverage
and the board options (`ARM64_FDT_HANDOFF`, Molokai TLMM/ICC, GPUCC,
DRM + panel, touch, pstore).

### Moving to a newer -rc

Whole trees are large; the tag-to-tag delta is not:

```sh
curl -o delta.diff 'https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/rawdiff/?id=v7.4-rc6&id2=v7.4-rc7'
# cgit emits rawdiff reversed: apply with -R on an old-base tree
patch -p1 -R < delta.diff
SKIP_SCHED_OVERLAY=1 ./scripts/build.sh "$PWD" r1
```

If the PRJC patch rejects scheduler hunks on the new base, the merged
scheduler files in `patches/prjc-rc7-sched/` are installed with:

```sh
PRJC_RC7=1 SKIP_SCHED_OVERLAY=1 ./scripts/build.sh /path/to/linux-7.4-rc7 r1
```

## Test on the phone

Nothing is flashed by default:

```bash
./scripts/next-test.sh out/boot-stockdtb-rsc.img [adb-serial]
```

Boots the image, waits for Android, pulls `/sys/fs/pstore` and prints the
mainline log. `docs/BOOT_TEST.md` covers the images, the `init_boot`
workflow and rollback; `fw_vantage/init_boot_ksu.img` is the stock
rooted rollback image and `fw_vantage/init_boot_working_20261223.img`
is the current SukiSU Nova-patched stock Android 17 baseline.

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
| `scripts/upgrade-base.sh` | move the port to a newer `-rc` |
| `scripts/base-diff.sh` | warn when overlay files changed upstream |
| `scripts/super_extract.py` | read `super.img_sparsechunk.*` in place |
| `scripts/erofs_extract.py` | minimal EROFS reader (vendor partition) |
| `scripts/fetch_firmware.sh` | pull GPU firmware out of the stock zip |
| `scripts/panel_commands.py` | vendor DSI command blobs to mainline C |
| `scripts/check_dtb_drivers.py` | DT nodes vs built-in drivers |

## Layout

```text
patches/          CachyOS PRJC 7.4 patch, Kaanapali DSI1 patch
overlay/          files copied into the kernel tree
configs/          vantage_defconfig (savedefconfig output)
dts/              stock DTBs, upstream DTS reference, panel data
initramfs/        init.c for the bring-up initramfs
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
- Tests use `fastboot boot` (no write) by default.
- The only partition written during bring-up is `init_boot`, and
  `fw_vantage/init_boot_ksu.img` / `fw_vantage/init_boot_working_20261223.img`
  restore known-good states.
- Before writing `init_boot` again, keep a verified offline/UFS-programmer
  recovery path: the 2026-12-15 incident corrupted other partitions, not
  `init_boot`; data was preserved by aligning the partition table offline.
- The phone runs stock Android 17 (`A171SWVH.21-16-16-2`) + **SukiSU Nova
  v3.0.0**; userdata is intact. Root policy is SukiSU Nova (the standard
  KernelSU v3.3.2 LKM path is dropped because it fails to boot the phone).
