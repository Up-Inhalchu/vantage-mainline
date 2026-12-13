# vantage-mainline

Mainline Linux bring-up for the Motorola Signature `XT2603-1`
(`vantage`, Qualcomm **SM8845 / ALOR**).

Goal: Linux **7.4-rc6** + CachyOS **PRJC/PDS** scheduler, booting on this phone.

> **STATUS: NO BOOT TEST YET.**
> The tree builds a working arm64 `Image` and `alor-vantage.dtb`, plus
> ready-to-pack `boot.img` / `vendor_boot.img` and an initramfs. Nothing
> has been booted on the phone yet - the first test must be
> `fastboot boot` (zero flash), see `docs/BOOT_TEST.md`.

## Progress

- [x] Linux 7.4-rc6 arm64 cross-build, `arch/arm64/boot/Image`
- [x] CachyOS PRJC 7.4 patch forward-ported to 7.4-rc6
      (two API differences fixed manually)
- [x] `CONFIG_SCHED_ALT=y`, `CONFIG_SCHED_PDS=y`
- [x] QCOM-trimmed config: `configs/vantage_defconfig`
- [x] Real DTBs extracted from the stock `vendor_boot.img` / `dtbo.img`
      (SoC `qcom,alor`, board `vantage`)
- [x] Official `vantage` DTS source imported from Motorola
      `kernel-devicetree` as the hardware reference
- [x] ALOR TLMM pinctrl driver compiled into the kernel
- [x] ALOR GCC clock driver compiled into the kernel, with real
      vdd-class regulator voting wired into `qcom_cc_really_probe()`
- [x] ALOR UFS PHY compatible (`qcom,ufs-phy-qmp-v4-canoe`) added to the
      mainline QMP UFS PHY driver; Canoe calibration tables match
- [x] RPMh RSC / RPMh clock (`qcom,alor-rpmh-clk`) and SPMI PMIC arbiter
      (`qcom,canoe-spmi-pmic-arb`) aligned with mainline
- [x] Vendor RPMh regulator binding ported as `rpmh-regulator-alor`
- [x] ALOR interconnect: vendor `alor.c` node table + `qnoc-qos` QoS +
      multi-voter provider merged into the 7.4 ICC core
- [x] Bring-up DTS: `alor.dtsi` + `alor-vantage.dts`
      (cpus/psci/GIC/timer, TLMM, GCC, TCSR, RPMh RSC + rpmhcc, PDC,
      SPMI arbiter, debug UART, UFS + PHY, USB, RPMh regulators)
- [x] Initramfs (static aarch64 init + shell) and Android boot /
      vendor_boot v4 packer
- [ ] ALOR CAMCC (requires the vendor CRM/Taycan PLL framework; disabled)
- [ ] PMIC child devices (PMK8850 / PM8550 / PM8010 / PMR735D / PMIH010x)
- [ ] Display (downstream `sde-kms`, BOE ILI97680A 1264x2780)
- [ ] Touch, audio, camera
- [ ] GPU (`gpucc-alor` is not published by Motorola; see `docs/GPU.md`)
- [ ] Android userspace for mainline DRM (`android/`): minigbm +
      drm_hwcomposer + Turnip/Freedreno; requires a source-built Android
- [ ] First boot on hardware

> **Upstream status**: the device is being upstreamed as
> `motorola,vantage` on `qcom,molokai` (SM8845, a Kaanapali derivative).
> See `docs/UPSTREAM_SERIES.md` before starting new porting work - the
> upstream series supersedes the hand-built DTS in this repo.
>
> Reference only: Motorola `kernel-common` 6.12.58 is used to compare
> behavior and bindings. This project does **not** build the 6.12 vendor
> kernel; the deliverable is mainline 7.4.
>
> Upstream survey: `docs/UPSTREAM.md`. Linux 7.4 has the generic Qualcomm
> IP drivers but no ALOR SoC, no vantage board and no ILI97680A panel.

## Kernel identity

The kernel release name is:

```
linux-halcyon_rain-aarch64-7.4.0-rc6-r1
└──────── package name ───────┘ └version┘└rev┘
uname -r: 7.4.0-rc6-halcyon_rain-aarch64-r1
```

The ARM64 successor of the retired `amd64v3` stack. The revision (`rN`) is
the build/revision counter and lives in `configs/vantage_defconfig`
(`CONFIG_LOCALVERSION`). Bump it for a new build, or pass it explicitly:

```sh
./scripts/build.sh /path/to/linux-7.4-rc6 r2
```

`CONFIG_LOCALVERSION_AUTO` is off so the name is deterministic.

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

## Two build lines

| Line | Script | Purpose |
|---|---|---|
| 7.4 + PDS | `scripts/build.sh` | the `halcyon_rain-aarch64` kernel with the CachyOS PRJC/PDS scheduler, on the hand-ported vendor drivers |
| linux-next | `scripts/build-next.sh` | hardware bring-up on the official Molokai/vantage upstream path (no PDS yet) |

The upstream series supersedes the hand-built DTS; see
`docs/UPSTREAM_SERIES.md`.

## Build

Requirements: Linux 7.4-rc6 source tree, Clang/LLVM, make, bc, bison, flex,
pahole, lz4, zstd, cpio, rsync, zig (for the initramfs).

```bash
./scripts/build.sh /path/to/linux-7.4-rc6          # Image + DTB
./scripts/mkinitramfs.sh                            # out/initramfs.cpio.gz
STOCK_VENDOR_BOOT=/path/to/vendor_boot.img \
  ./scripts/mkimage.sh \
    /path/to/linux-7.4-rc6/arch/arm64/boot/Image \
    /path/to/linux-7.4-rc6/arch/arm64/boot/dts/qcom/alor-vantage.dtb
```

`scripts/build.sh`:

1. applies `patches/0001-prjc-cachy-7.4.patch` (rejects allowed)
2. overlays the 7.4-rc6 scheduler fixes and ALOR drivers from `overlay/`
3. installs `configs/vantage_defconfig`
4. builds `Image` and `dtbs`

## Tools

- `scripts/bootimg.py` - Android boot / vendor_boot v4 unpack and pack
- `scripts/mkinitramfs.sh` - static init + shell initramfs (zig cc musl)
- `scripts/mkimage.sh` - pack Image/DTB into boot + vendor_boot images
- `scripts/super_extract.py` - read `super.img_sparsechunk.*` and extract
  dynamic partitions (vendor, system, ...) without expanding the image
- `scripts/erofs_extract.py` - minimal EROFS reader for the vendor partition
- `scripts/extract_vendor_dtb.py`, `scripts/fdt_dump.py` - DTB tools

## Layout

```text
patches/          original CachyOS PRJC 7.4 patch
overlay/          files to copy into the kernel tree (includes 7.4-rc6 fixes)
configs/          QCOM-trimmed vantage_defconfig
dts/              vendor_boot.dtb / dtbo_0.dtb decompiled from stock firmware
initramfs/        init.c for the bring-up initramfs
vendor-drivers/   official ALOR driver sources (GCC/PINCTRL/ICC/CAMCC)
scripts/          build, image packing and extraction tools
docs/PORTING.md   subsystem alignment matrix
docs/UPSTREAM.md  what Linus/upstream already provides (and what it does not)
docs/BOOT_TEST.md how to test the kernel without losing data
docs/GPU.md       GPU stack decision
docs/UPSTREAM_SERIES.md  the official Molokai/vantage patch series
```

## Safety

- Kernel images never touch `userdata` / `metadata`; see `docs/BOOT_TEST.md`.
- First hardware test must be `fastboot boot` (no flash).
- The phone is still on stock Android + KernelSU; userdata has not been
  touched.
