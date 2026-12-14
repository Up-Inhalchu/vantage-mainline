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

Verified offline:

- [x] Linux 7.4-rc6 arm64 build with CachyOS PRJC/PDS
- [x] Bring-up DTS `alor.dtsi` + `alor-vantage.dts` compiles
- [x] Vendor drivers ported and compiled into 7.4: ALOR GCC (real
      vdd-class voting), TLMM, RPMh clock, SPMI arbiter, UFS PHY,
      interconnect, RPMh regulators, PMIC/PON/RTC/GPIO/temp-alarm,
      ICE + UFS OPP, SCMI CPU frequency, USB, TCSR
- [x] initramfs, boot/vendor_boot v4 packer, super/EROFS extractors
- [x] Official upstream series located: `motorola,vantage` on
      `qcom,molokai` (Venkat Yadlapati, 11 patches, in review)
- [x] Official vantage DTS reconstructed losslessly and built on
      `kaanapali.dtsi` in linux-next
- [x] linux-next has Molokai TLMM, Molokai GPUCC and Adreno 829
- [x] Backport to 7.4: Molokai TLMM, GPUCC, socinfo, UBWC, pd-mapper, Adreno 829, Molokai interconnect
- [x] `ARM64_FDT_HANDOFF`: the 7.4 Image embeds our DTB and can boot it while keeping the bootloader memory map/initrd

In progress:

- [ ] Backport `molokai.dtsi` + the official vantage DTS onto 7.4's
      `kaanapali.dtsi`

Not done:

- [ ] First boot on hardware
- [ ] GPU, display, touch, audio, camera, charging
- [ ] Full Molokai backport (GPUCC + A829 delta, PDC/socinfo/UBWC/
      pd-mapper one-liners)
- [ ] Android userspace for mainline DRM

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

## Verify a build

```bash
./scripts/verify.sh /path/to/built/linux-tree
```

Checks the Image, the kernel release name, the vantage DTB, the
DTB-vs-driver coverage and the options this board needs
(`ARM64_FDT_HANDOFF`, Molokai TLMM/ICC, Kaanapali GPUCC, DRM + panel,
pstore).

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
docs/STATUS.md   consolidated state, test images and next actions
docs/BOOT_LOG.md what the first hardware boots showed
```

## Safety

- Kernel images never touch `userdata` / `metadata`; see `docs/BOOT_TEST.md`.
- First hardware test must be `fastboot boot` (no flash).
- The phone is still on stock Android + KernelSU; userdata has not been
  touched.
