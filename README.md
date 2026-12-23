# vantage-mainline

Mainline Linux bring-up for the Motorola Signature `XT2603-1`
(`vantage`, Qualcomm **SM8845 / Molokai**, a Kaanapali derivative; the
vendor software platform string is `canoe`).

Goal: Linux **7.4 final** + CachyOS **PRJC/PDS** scheduler, booting on this
phone with **SukiSU Nova v3.0.0** built into the kernel.

> **STATUS: 7.4 final + PRJC/PDS + SukiSU Nova builds cleanly.**
> Starting from a pristine `linux-7.4.tar.xz`, the repository builds
> `7.4.0-halcyon_rain-aarch64-r1` with SukiSU Nova v3.0.0 built-in
> (`CONFIG_KSU=y`, version 35000) and verifies 175 enabled DT nodes with a
> built-in driver. On hardware, the 7.4-rc7 bring-up reached an initramfs
> shell through the stock vendor-DTB handoff with USB ACM
> (`/dev/ttyACM0`), the simple-framebuffer console and all six UFS LUNs.
> The equivalent **7.4 final on-device test is still pending**; the phone
> remains on stock Android 17 + SukiSU Nova. Read `docs/STATUS.md` first.

## Progress

On hardware (last on-device run: 7.4-rc7):

- [x] Bootloader accepts and boots the mainline image (`fastboot boot`)
- [x] Kernel reaches the initramfs shell on hardware
- [x] USB ACM console (`hr.usb=1`) and framebuffer console (`console=tty0`)
- [x] UFS enumerates all six LUNs; Android partitions are visible
- [x] Molokai TLMM pinctrl binds and registers the GPIO chip
- [ ] 7.4 final on-device boot test (offline build verified)
- [ ] SMMU handoff validated (QSMMU v500 / TBU); currently `initcall_blacklist=arm_smmu_init`
- [ ] GPIO IRQ domain (keys/touch wait for it)
- [ ] SukiSU Nova v3.0.0 built-in root verified end-to-end on mainline

In the tree (built and clean-room verified on Linux 7.4 final):

- [x] Linux 7.4 final arm64 with CachyOS PRJC/PDS (`7.4.0-halcyon_rain-aarch64-r1`)
- [x] SukiSU Nova v3.0.0 built-in (`drivers/kernelsu`, `CONFIG_KSU=y`, reports version 35000)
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
- [x] SMMU pinned/handoff support in `overlay/` (still blacklisted on boot)
- [x] initramfs with shell, panic marker and USB ACM console
- [ ] Audio, camera, video, Wi-Fi/BT, charging UI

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
| **7.4 final + PDS + SukiSU Nova** | `scripts/build.sh` | the deliverable kernel |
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

# full deliverable config (vantage_defconfig)
./scripts/build.sh /path/to/linux-7.4 r1

# bring-up self-recovery config (forced panic cmdline, stock-DTB baseline)
BRINGUP=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r1

./scripts/mkinitramfs.sh                            # out/initramfs.cpio.gz
./scripts/mkimage.sh \
  /path/to/linux-7.4/arch/arm64/boot/Image \
  /path/to/linux-7.4/arch/arm64/boot/dts/qcom/kaanapali-motorola-vantage.dtb
```

`scripts/build.sh` applies the CachyOS PRJC/PDS patch, installs the merged
scheduler files from `patches/prjc-merged-sched/`, overlays `overlay/`
(backported drivers, board DTS, persistent built-in DTB handoff, SMMU
pinned/handoff support, pinctrl bring-up workaround and SukiSU Nova
v3.0.0 under `drivers/kernelsu/`), applies the Kaanapali DSI1 and panic
patches, installs the defconfig (`CONFIG_ARM64_FDT_HANDOFF=y`,
`CONFIG_KSU=y`) and builds `Image` + `dtbs`.

SukiSU Nova is built into the non-GKI mainline kernel:

- `drivers/kernelsu/` is SukiSU-Nova v3.0.0 `kernel/` plus its UAPI headers;
  `drivers/Kconfig` and `drivers/Makefile` wire it in.
- Required config: `CONFIG_KSU=y`, `CONFIG_KSU_MANUAL_SU=y`,
  `CONFIG_KPROBES=y`, `CONFIG_EXT4_FS=y`, `CONFIG_KALLSYMS_ALL=y`,
  `CONFIG_SECURITY_SELINUX=y` (with `CONFIG_SECURITY_NETWORK=y`) and
  `CONFIG_FTRACE_SYSCALLS=y` (which selects `CONFIG_TRACING` and
  `CONFIG_TRACEPOINTS`).
- `drivers/kernelsu/Kbuild` pins `KSU_VERSION=35000` and
  `v3.0.0-a900f6d8@release`, matching the SukiSU Nova `com.sukisu.nova`
  manager and the stock Android 17 baseline.
- `overlay/Kbuild` orders `drivers/built-in.a` after `security/built-in.a`
  so the generated `security/selinux/flask.h` exists when `drivers/kernelsu`
  compiles.

For the stock Android 17 daily driver, SukiSU Nova remains in its bundled
`init_boot` mode (`ksuinit` + `kernelsu.ko`) and is backed up as
`fw_vantage/init_boot_working_20261223.img`. The obsolete standard KernelSU
v3.3.2 LKM is not used or carried in the mainline tree.

The repository is self-contained: starting from the untouched
`linux-7.4.tar.xz`, `./scripts/verify.sh` on the built bring-up tree reports
**175 enabled DT nodes, 0 without a driver** and the kernel version
`7.4.0-halcyon_rain-aarch64-r1`.

## Verify

```bash
./scripts/verify.sh /path/to/built/linux-tree
```

Checks the Image, the release name, the board DTB, DTB-vs-driver coverage
and the key board options (`ARM64_FDT_HANDOFF`, Molokai TLMM/ICC, GPUCC,
DRM + panel, pstore, PRJC/PDS and SukiSU Nova built-in).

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

Nothing is flashed by default:

```bash
./scripts/next-test.sh out/boot-stockdtb-rsc.img [adb-serial]
```

Boots the image, waits for Android, pulls `/sys/fs/pstore` and prints the
mainline log. `docs/BOOT_TEST.md` covers the images, the `init_boot`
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
overlay/          files copied into the kernel tree (incl. drivers/kernelsu/)
configs/          vantage_defconfig, vantage_bringup_defconfig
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
  v3.0.0**; userdata is intact. Root policy is SukiSU Nova only (the standard
  KernelSU v3.3.2 LKM path is dropped because it fails to boot the phone).
